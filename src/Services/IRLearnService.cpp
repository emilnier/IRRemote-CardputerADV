#include "IRLearnService.h"
#include <SD.h>
#include <IRremote.hpp>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>

namespace services {

IRLearnService::IRLearnService()
    : globalContext(contexts::GlobalContext::getInstance()) {}

void IRLearnService::begin() {
    // 初始化 IR 接收器
    IrReceiver.begin(globalContext.getIrRxPin(), DISABLE_LED_FEEDBACK);
    loadIndex();
}

// ─── 学习流程 ───
void IRLearnService::startLearn() {
    if (learnMode) return;
    learnMode     = true;
    learnCaptured = false;
    learnRawBuf.clear();
    learnStartMs  = millis();
    IrReceiver.start();
}

void IRLearnService::stopLearn() {
    learnMode     = false;
    learnCaptured = false;
    learnRawBuf.clear();
    IrReceiver.stop();
}

void IRLearnService::cancelLearn() {
    learnCaptured = false;
    learnRawBuf.clear();
    learnStartMs = millis();   // 重置超时, 继续等下一次
}

bool IRLearnService::isLearning() const { return learnMode; }
bool IRLearnService::isCaptured() const { return learnCaptured; }

void IRLearnService::pollReceiver() {
    if (!learnMode) return;

    // 30s 超时
    if (millis() - learnStartMs > LEARN_TIMEOUT_MS) {
        stopLearn();
        return;
    }

    if (IrReceiver.decode()) {
        learnCaptured = true;
        learnRawBuf.clear();

        uint16_t rawlen = IrReceiver.decodedIRData.rawlen;
        if (rawlen > 0) {
            // rawbuf[0] 是 initial gap, 从 rawbuf[1] 开始是实际 mark/space
            for (IRRawlenType i = 1; i < rawlen; i++) {
                uint32_t us = (uint32_t)IrReceiver.irparams.rawbuf[i] * MICROS_PER_TICK;
                learnRawBuf.push_back((uint16_t)us);
            }
            learnFreq = 38000;
        }
        IrReceiver.resume();
    }
}

const std::vector<uint16_t>& IRLearnService::getLastCaptured() const {
    return learnRawBuf;
}

bool IRLearnService::saveRaw(const std::string& filePath, uint16_t freqHz) {
    if (learnRawBuf.empty()) return false;
    File f = SD.open(filePath.c_str(), FILE_WRITE);
    if (!f) return false;
    f.write((uint8_t*)&freqHz, 2);
    uint16_t rawlen = learnRawBuf.size();
    f.write((uint8_t*)&rawlen, 2);
    f.write((uint8_t*)learnRawBuf.data(), rawlen * 2);
    f.close();
    return true;
}

bool IRLearnService::save(const std::string& name) {
    if (!learnCaptured || learnRawBuf.empty()) return false;
    if (!globalContext.getSdMounted()) return false;

    char fileName[64];
    snprintf(fileName, sizeof(fileName), "%s/ir_%04d.raw", SD_LEARNED_DIR, nextLearnId);

    if (!saveRaw(fileName, learnFreq)) return false;

    IRLearnedEntry entry;
    entry.id        = nextLearnId++;
    entry.name      = name;
    entry.file      = std::string(fileName);
    entry.frequency = learnFreq;
    learnedList.push_back(entry);
    saveIndex();

    learnCaptured = false;
    learnRawBuf.clear();
    learnMode = false;   // 保存后退出学习模式
    return true;
}

// ─── 已学码管理 ───
void IRLearnService::loadIndex() {
    learnedList.clear();
    nextLearnId = 1;
    if (!globalContext.getSdMounted()) return;
    if (!SD.exists(SD_LEARNED_INDEX)) return;

    File f = SD.open(SD_LEARNED_INDEX, FILE_READ);
    if (!f) return;
    std::string content;
    content.reserve(f.size() + 1);
    while (f.available()) content += (char)f.read();
    f.close();

    JsonDocument doc;
    if (deserializeJson(doc, content) != DeserializationError::Ok) return;

    for (JsonVariant entry : doc.as<JsonArray>()) {
        IRLearnedEntry e;
        e.id        = entry["id"] | 0;
        e.name      = entry["name"] | "";
        e.file      = entry["file"] | "";
        e.frequency = entry["frequency"] | 38000;
        learnedList.push_back(e);
        if (e.id >= nextLearnId) nextLearnId = e.id + 1;
    }
}

void IRLearnService::saveIndex() {
    if (!globalContext.getSdMounted()) return;
    JsonDocument doc;
    for (auto& e : learnedList) {
        JsonObject obj = doc.add<JsonObject>();
        obj["id"]        = e.id;
        obj["name"]      = e.name;
        obj["file"]      = e.file;
        obj["frequency"] = e.frequency;
    }
    File f = SD.open(SD_LEARNED_INDEX, FILE_WRITE);
    if (!f) return;
    serializeJson(doc, f);
    f.close();
}

const std::vector<IRLearnedEntry>& IRLearnService::getList() const { return learnedList; }
int IRLearnService::getCount() const { return learnedList.size(); }

bool IRLearnService::play(int id) {
    if (!globalContext.getSdMounted()) return false;
    std::string path;
    for (auto& e : learnedList) {
        if (e.id == id) { path = e.file; break; }
    }
    if (path.empty()) return false;

    File f = SD.open(path.c_str(), FILE_READ);
    if (!f) return false;

    uint16_t freqHz = 0, rawlen = 0;
    if (f.read((uint8_t*)&freqHz, 2) != 2 ||
        f.read((uint8_t*)&rawlen, 2) != 2 || rawlen == 0) {
        f.close();
        return false;
    }

    uint16_t* rawBuf = (uint16_t*)malloc(rawlen * 2);
    if (!rawBuf) { f.close(); return false; }
    if (f.read((uint8_t*)rawBuf, rawlen * 2) != (int)(rawlen * 2)) {
        free(rawBuf); f.close(); return false;
    }
    f.close();

    int targetPin = globalContext.getActiveIrTxPin();
    if (IrSender.sendPin != targetPin) IrSender.setSendPin(targetPin);

    uint16_t freqKHz = freqHz / 1000;
    if (freqKHz == 0) freqKHz = 38;

    // 学习模式发射时暂停接收避免自捕获
    if (learnMode) IrReceiver.stop();
    IrSender.sendRaw(rawBuf, rawlen, freqKHz);
    if (learnMode) { delay(50); IrReceiver.start(); }

    free(rawBuf);
    return true;
}

bool IRLearnService::remove(int id) {
    for (auto it = learnedList.begin(); it != learnedList.end(); ++it) {
        if (it->id == id) {
            SD.remove(it->file.c_str());
            learnedList.erase(it);
            saveIndex();
            return true;
        }
    }
    return false;
}

} // namespace services
