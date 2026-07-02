#include "IRextService.h"
#include <SD.h>
#include <IRremote.hpp>
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace services {

IRextService::IRextService()
    : globalContext(contexts::GlobalContext::getInstance()) {}

void IRextService::begin() {
    // IrSender 在 InfraredService 中已 begin; 此处仅清状态
    enumState = IRExtEnumState::IDLE;
    enumIdx = 0;
    hits.clear();
}

void IRextService::freeBin() {
    if (binData) {
        free(binData);
        binData = nullptr;
        binLen = 0;
    }
    ir_close();   // ir_close() 内部会调用 ir_ac_binary_close / ir_tv_binary_close 完成清理
}

// ─── bin 列表 ───
void IRextService::loadBinList() {
    binList.clear();
    if (!globalContext.getSdMounted()) return;

    File root = SD.open(SD_IREXT_BIN_DIR);
    if (!root || !root.isDirectory()) return;

    File f = root.openNextFile();
    while (f) {
        std::string name = f.name();
        if (name.size() >= 4 && name.compare(name.size() - 4, 4, ".bin") == 0) {
            IRExtBinEntry entry;
            entry.path = std::string(SD_IREXT_BIN_DIR) + "/" + name;
            entry.name = name;

            // 文件名格式: cat_sub_xxx.bin (upload_bins.py prepare 生成)
            int us1 = name.find('_');
            int us2 = (us1 != std::string::npos) ? name.find('_', us1 + 1) : std::string::npos;
            if (us1 != std::string::npos && us2 != std::string::npos) {
                entry.cat    = atoi(name.substr(0, us1).c_str());
                entry.subcat = atoi(name.substr(us1 + 1, us2 - us1 - 1).c_str());
            } else {
                entry.cat    = testCat;
                entry.subcat = testSubcat;
            }
            binList.push_back(entry);
        }
        f = root.openNextFile();
    }
    // 排序: 按文件名升序 (与 upload_bins.py 生成的序号一致)
    std::sort(binList.begin(), binList.end(),
              [](const IRExtBinEntry& a, const IRExtBinEntry& b) { return a.name < b.name; });
}

const std::vector<IRExtBinEntry>& IRextService::getBinList() const { return binList; }
IRExtEnumState IRextService::getEnumState() const { return enumState; }
int  IRextService::getEnumIndex() const { return enumIdx; }
const std::vector<int>& IRextService::getHits() const { return hits; }

bool IRextService::loadBin(const std::string& path, int cat, int subcat) {
    freeBin();
    File f = SD.open(path.c_str());
    if (!f) return false;
    int sz = f.size();
    binData = (unsigned char*)malloc(sz);
    if (!binData) { f.close(); return false; }
    f.read(binData, sz);
    f.close();
    binLen = sz;

    if (IR_DECODE_FAILED == ir_binary_open(cat, subcat, binData, binLen)) {
        freeBin();
        return false;
    }
    return true;
}

bool IRextService::loadCurrent() {
    if (enumIdx < 0 || enumIdx >= (int)binList.size()) return false;
    const IRExtBinEntry& e = binList[enumIdx];
    return loadBin(e.path, e.cat, e.subcat);
}

bool IRextService::sendCurrent() {
    if (!binData) return false;

    uint16_t rawLen = 0;
    if (isAc) {
        t_remote_ac_status acStatus = {};
        acStatus.ac_power      = (t_ac_power)ac.power;
        acStatus.ac_temp       = (t_ac_temperature)(ac.temp - 16);
        acStatus.ac_mode       = (t_ac_mode)ac.mode;
        acStatus.ac_wind_speed = (t_ac_wind_speed)ac.fan;
        acStatus.ac_wind_dir   = (t_ac_swing)ac.swing;
        rawLen = ir_decode(ac.funcCode, rawBuf, &acStatus);
    } else {
        rawLen = ir_decode(keycode, rawBuf, nullptr);
    }
    if (rawLen == 0) return false;

    // 切换到当前生效 IR 引脚
    int targetPin = globalContext.getActiveIrTxPin();
    if (IrSender.sendPin != targetPin) IrSender.setSendPin(targetPin);

    IrSender.sendRaw(rawBuf, rawLen, 38);
    return true;
}

// ─── 枚举控制 ───
void IRextService::enumStart() {
    if (binList.empty()) return;
    enumIdx = 0;
    hits.clear();
    enumState = IRExtEnumState::RUNNING;
    if (loadCurrent()) sendCurrent();
}

void IRextService::enumNext() {
    if (enumState != IRExtEnumState::RUNNING && enumState != IRExtEnumState::PAUSED) return;
    enumIdx++;
    if (enumIdx >= (int)binList.size()) {
        enumState = IRExtEnumState::DONE;
        return;
    }
    enumState = IRExtEnumState::RUNNING;
    if (loadCurrent()) sendCurrent();
}

void IRextService::enumResend() {
    if (enumState != IRExtEnumState::RUNNING && enumState != IRExtEnumState::PAUSED) return;
    sendCurrent();
}

void IRextService::enumSkip() {
    if (enumState != IRExtEnumState::RUNNING && enumState != IRExtEnumState::PAUSED) return;
    enumIdx++;
    if (enumIdx >= (int)binList.size()) enumState = IRExtEnumState::DONE;
}

void IRextService::enumMarkHit() {
    if (enumState != IRExtEnumState::RUNNING && enumState != IRExtEnumState::PAUSED) return;
    hits.push_back(enumIdx);
}

void IRextService::enumGoto(int n) {
    if (n < 1 || n > (int)binList.size()) return;
    enumIdx = n - 1;
    enumState = IRExtEnumState::RUNNING;
    if (loadCurrent()) sendCurrent();
}

// ─── AC 参数 ───
IRExtAcStatus& IRextService::getAcStatus() { return ac; }

void IRextService::setAcTemperature(int t) {
    if (t < 16) t = 16; if (t > 30) t = 30;
    ac.temp = t;
    ac.funcCode = 0;
    if (binData) sendCurrent();
}

void IRextService::setAcMode(int m) {
    if (m < 0 || m > 4) return;
    ac.mode = m;
    ac.funcCode = 1;
    if (binData) sendCurrent();
}

void IRextService::setAcFan(int f) {
    if (f < 0 || f > 3) return;
    ac.fan = f;
    ac.funcCode = 9;
    if (binData) sendCurrent();
}

void IRextService::setAcSwing(int s) {
    if (s < 0 || s > 1) return;
    ac.swing = s;
    ac.funcCode = (s == 0) ? 10 : 11;
    if (binData) sendCurrent();
}

void IRextService::setAcPower(int p) {
    if (p < 0 || p > 1) return;
    ac.power = p;
    ac.funcCode = 0;
    if (binData) sendCurrent();
    if (p == 1) ac.power = 0;  // 发完关机指令复位, 下次 resend 仍开机
}

void IRextService::setTvMode(int kc) {
    isAc = false;
    keycode = kc;
}

void IRextService::setCategory(int cat, int sub) {
    testCat = cat;
    testSubcat = sub;
}

bool IRextService::isAcMode() const { return isAc; }
int  IRextService::getKeycode() const { return keycode; }

// IRext 内部日志回调 (C 库调用)
extern "C" void serialPrint(int logType, const char* fmt, ...) {
    if (logType < 2) return;
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Serial.println(buf);
}

} // namespace services
