#include "WebTerminalService.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ArduinoJson.h>
#include <Base64.h>
#include <SD.h>
#include <IRremote.hpp>
#include <Services/IRextService.h>   // 提供 ir_binary_open / ir_close 的 extern "C" 声明
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace services {

// 全局对象指针 — 必须用指针在 begin() 中动态创建, 不能用静态对象!
// 因为静态对象在 main() 之前构造, 此时 WiFi/network 尚未初始化, 会导致 boot loop
static AsyncWebServer*  webServer = nullptr;
static AsyncWebSocket*  ws        = nullptr;
static DNSServer*       dnsServer = nullptr;
static WiFiServer*      tcpServer = nullptr;
static WiFiClient*      tcpClient = nullptr;

WebTerminalService::WebTerminalService()
    : globalContext(contexts::GlobalContext::getInstance()) {
    sInstance = this;
}

WebTerminalService* WebTerminalService::sInstance = nullptr;
WebTerminalService* WebTerminalService::getInstance() { return sInstance; }

void WebTerminalService::bind(IRextService* ir, IRLearnService* lrn) {
    irext = ir;
    learn = lrn;
}

void WebTerminalService::print(const char* fmt, ...) {
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    Serial.println(buf);

    std::string line(buf);
    termLog.push_back(line);
    if (termLog.size() > 128) termLog.erase(termLog.begin());

    // ESPAsyncWebServer v3 textAll 接受 String 或 buffer+length
    if (ws) {
        String wsMsg = String(line.c_str()) + "\n";
        ws->textAll(wsMsg);
    }
}

std::string WebTerminalService::enumStateStr() {
    switch (irext->getEnumState()) {
        case IRExtEnumState::IDLE:    return "IDLE";
        case IRExtEnumState::RUNNING: return "RUNNING";
        case IRExtEnumState::PAUSED:  return "PAUSED";
        case IRExtEnumState::DONE:    return "DONE";
    }
    return "?";
}

void WebTerminalService::broadcastLearnList() {
    if (!learn) return;
    std::string msg = "[LEARN] list:";
    for (auto& e : learn->getList()) {
        char line[80];
        snprintf(line, sizeof(line), " #%d \"%s\" freq=%d", e.id, e.name.c_str(), e.frequency);
        msg += line;
    }
    print("%s", msg.c_str());
}

void WebTerminalService::broadcastAcStatus() {
    if (!irext) return;
    auto& ac = irext->getAcStatus();
    const char* modeStr[] = {"制冷","制热","自动","送风","除湿"};
    const char* fanStr[]  = {"自动","低","中","高"};
    print("[AC] %s %d℃ %s 风速:%s 扫风:%s",
          ac.power==0?"开机":"关机", ac.temp,
          ac.mode>=0&&ac.mode<=4 ? modeStr[ac.mode] : "?",
          ac.fan>=0&&ac.fan<=3 ? fanStr[ac.fan] : "?",
          ac.swing==0?"开":"关");
}

void WebTerminalService::broadcastEnumStatus() {
    if (!irext) return;
    print("[ENUM] %s [%d/%d] 命中:%d",
          enumStateStr().c_str(),
          irext->getEnumIndex() + 1,
          (int)irext->getBinList().size(),
          (int)irext->getHits().size());
}

} // namespace services

namespace services {

void WebTerminalService::handleCommand(const std::string& raw) {
    std::string cmd = raw;
    // trim
    while (!cmd.empty() && (cmd.back() == '\r' || cmd.back() == '\n' || cmd.back() == ' ')) cmd.pop_back();
    size_t start = 0;
    while (start < cmd.size() && cmd[start] == ' ') start++;
    cmd = cmd.substr(start);
    if (cmd.empty()) return;

    print("> %s", cmd.c_str());

    // 转小写做匹配 (保留原 cmd 用于参数)
    std::string lower = cmd;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // ─── 帮助 ───
    if (lower == "help") { cmdHelp(); return; }
    if (lower == "status") { cmdStatus(); return; }
    if (lower == "list") { cmdList(); return; }

    // ─── 枚举 ───
    if (lower == "start") { irext->enumStart(); broadcastEnumStatus(); return; }
    if (lower == "next" || lower == "n") { irext->enumNext(); broadcastEnumStatus(); return; }
    if (lower == "resend" || lower == "r") { irext->enumResend(); return; }
    if (lower == "skip" || lower == "s") { irext->enumSkip(); broadcastEnumStatus(); return; }
    if (lower == "hit" || lower == "h") {
        irext->enumMarkHit();
        if (!irext->getBinList().empty()) {
            int idx = irext->getEnumIndex();
            if (idx >= 0 && idx < (int)irext->getBinList().size()) {
                print("🎯 命中! #%d %s", idx+1, irext->getBinList()[idx].name.c_str());
            }
        }
        irext->enumNext();
        broadcastEnumStatus();
        return;
    }
    if (lower.rfind("goto ", 0) == 0) {
        int n = atoi(cmd.c_str() + 5);
        irext->enumGoto(n);
        broadcastEnumStatus();
        return;
    }

    // ─── AC 控制 ───
    cmdAc(cmd);

    // ─── TV 模式 ───
    if (lower.rfind("settv", 0) == 0) {
        int kc = 0;
        sscanf(cmd.c_str(), "settv %d", &kc);
        irext->setTvMode(kc);
        print("[*] 切换为 TV 按键模式 keycode=%d", kc);
        return;
    }
    if (lower.rfind("setcat", 0) == 0) {
        int cat=1, sub=1;
        sscanf(cmd.c_str(), "setcat %d %d", &cat, &sub);
        irext->setCategory(cat, sub);
        print("[*] category=%d sub_category=%d", cat, sub);
        return;
    }

    // ─── IR 输出选择 ───
    cmdIr(lower);

    // ─── IR 学习 ───
    cmdLearn(lower, cmd);
}

void WebTerminalService::cmdAc(const std::string& cmd) {
    std::string lower = cmd;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (lower.rfind("temp", 0) == 0) {
        auto& ac = irext->getAcStatus();
        if (lower == "temp+")      irext->setAcTemperature(ac.temp + 1);
        else if (lower == "temp-") irext->setAcTemperature(ac.temp - 1);
        else {
            int t = ac.temp;
            sscanf(cmd.c_str(), "temp %d", &t);
            irext->setAcTemperature(t);
        }
        broadcastAcStatus();
        return;
    }
    if (lower.rfind("fan", 0) == 0) {
        auto& ac = irext->getAcStatus();
        if (lower == "fan+")      irext->setAcFan(std::min(ac.fan + 1, 3));
        else if (lower == "fan-") irext->setAcFan(std::max(ac.fan - 1, 0));
        else {
            int f = ac.fan;
            sscanf(cmd.c_str(), "fan %d", &f);
            irext->setAcFan(f);
        }
        broadcastAcStatus();
        return;
    }
    if (lower.rfind("swing", 0) == 0) {
        auto& ac = irext->getAcStatus();
        if (lower == "swing on")       irext->setAcSwing(0);
        else if (lower == "swing off") irext->setAcSwing(1);
        else                           irext->setAcSwing(ac.swing ? 0 : 1);
        broadcastAcStatus();
        return;
    }
    if (lower.rfind("mode", 0) == 0) {
        int m = irext->getAcStatus().mode;
        if      (lower.find("cool") != std::string::npos) m = 0;
        else if (lower.find("heat") != std::string::npos) m = 1;
        else if (lower.find("auto") != std::string::npos) m = 2;
        else if (lower.find("fan")  != std::string::npos) m = 3;
        else if (lower.find("dry")  != std::string::npos) m = 4;
        else sscanf(cmd.c_str(), "mode %d", &m);
        irext->setAcMode(m);
        broadcastAcStatus();
        return;
    }
    if (lower == "off") {
        irext->setAcPower(1);
        print("[*] 关机指令已发射");
        return;
    }
    if (lower.rfind("setac", 0) == 0) {
        int t=26,m=0,f=0,sw=0,pw=0;
        sscanf(cmd.c_str(), "setac %d %d %d %d %d", &t, &m, &f, &sw, &pw);
        auto& ac = irext->getAcStatus();
        ac.temp=t; ac.mode=m; ac.fan=f; ac.swing=sw; ac.power=pw; ac.funcCode=0;
        irext->sendCurrent();
        broadcastAcStatus();
        return;
    }
}

void WebTerminalService::cmdIr(const std::string& lower) {
    if (lower == "ir internal" || lower == "ir int") {
        globalContext.setIrOutputMode(0);
        print("[*] IR 输出切换为: 内部 (GPIO%d)", globalContext.getIrTxPin());
        return;
    }
    if (lower == "ir external" || lower == "ir ext") {
        globalContext.setIrOutputMode(1);
        print("[*] IR 输出切换为: 外部 (GPIO%d)", globalContext.getIrTxExternalPin());
        return;
    }
    if (lower == "ir status") {
        print("[*] IR 输出: %s (GPIO%d)",
              globalContext.getIrOutputMode() == 0 ? "内部" : "外部",
              globalContext.getActiveIrTxPin());
        return;
    }
}

void WebTerminalService::cmdLearn(const std::string& lower, const std::string& cmd) {
    if (lower == "learn") {
        if (irext->getEnumState() == IRExtEnumState::RUNNING) {
            print("[E] 枚举进行中, 无法进入学习模式");
            return;
        }
        learn->startLearn();
        print("[LEARN] 学习模式已开启 (30s 超时), 对准接收器按遥控器...");
        print("[LEARN] 捕获后输入 'learn save <名称>' 保存, 'learn cancel' 取消");
        return;
    }
    if (lower == "learn cancel") {
        learn->cancelLearn();
        print("[LEARN] 已取消当前捕获");
        return;
    }
    if (lower == "learn stop") {
        learn->stopLearn();
        print("[LEARN] 学习模式已关闭");
        return;
    }
    if (lower.rfind("learn save ", 0) == 0) {
        std::string name = cmd.substr(11);
        while (!name.empty() && name.back() == ' ') name.pop_back();
        while (!name.empty() && name.front() == ' ') name.erase(0, 1);
        if (name.empty()) {
            print("[E] 用法: learn save <名称>");
            return;
        }
        if (learn->save(name)) {
            print("[LEARN] 已保存: #%d \"%s\"",
                  learn->getList().back().id, learn->getList().back().name.c_str());
        } else {
            print("[E] 保存失败, 请先捕获红外码");
        }
        return;
    }
    if (lower.rfind("learn play ", 0) == 0) {
        int id = atoi(cmd.c_str() + 11);
        if (learn->play(id)) print("[LEARN] 已发射 #%d", id);
        else                 print("[E] 未找到学习码 #%d", id);
        return;
    }
    if (lower == "learn list") {
        broadcastLearnList();
        return;
    }
    if (lower.rfind("learn delete ", 0) == 0) {
        int id = atoi(cmd.c_str() + 13);
        if (learn->remove(id)) print("[LEARN] 已删除 #%d", id);
        else                   print("[E] 未找到学习码 #%d", id);
        return;
    }
}

void WebTerminalService::cmdStatus() {
    print("─── 状态 ─────────────────────────────");
    print("枚举    : %s  [%d/%d]",
          enumStateStr().c_str(),
          irext->getEnumIndex() + 1,
          (int)irext->getBinList().size());
    print("命中数  : %d", (int)irext->getHits().size());
    print("指令    : %s", irext->isAcMode() ? "AC(空调)" : "TV(按键)");
    if (irext->isAcMode()) {
        auto& ac = irext->getAcStatus();
        print("  空调参数: temp=%d mode=%d fan=%d swing=%d power=%d",
              ac.temp, ac.mode, ac.fan, ac.swing, ac.power);
    } else {
        print("  按键码  : %d", irext->getKeycode());
    }
    print("IR 输出 : %s (GPIO%d)",
          globalContext.getIrOutputMode()==0 ? "内部" : "外部",
          globalContext.getActiveIrTxPin());
    print("学习模式: %s%s",
          learn->isLearning() ? "开启" : "关闭",
          learn->isCaptured() ? " (已捕获,等待保存)" : "");
    print("已学码  : %d 条", learn->getCount());
    print("SD 卡   : %s", globalContext.getSdMounted() ? "已挂载" : "未挂载");
    print("──────────────────────────────────────");
}

void WebTerminalService::cmdList() {
    auto& bins = irext->getBinList();
    print("bin 文件列表 (%d):", (int)bins.size());
    for (int i = 0; i < (int)bins.size(); i++) {
        const char* mark = "";
        if (i == irext->getEnumIndex()) mark = " ◀";
        else {
            auto& hits = irext->getHits();
            if (std::find(hits.begin(), hits.end(), i) != hits.end()) mark = " ✓";
        }
        print("  %d: %s%s", i+1, bins[i].name.c_str(), mark);
    }
}

void WebTerminalService::cmdHelp() {
    print("╔══════════════════════════════════════╗");
    print("║   CardputerADV — 命令列表             ║");
    print("╠══════════════════════════════════════╣");
    print("║ 枚举控制                              ║");
    print("║  start/next/hit/resend/skip/goto <n> ║");
    print("║  status/list/help                     ║");
    print("╠══════════════════════════════════════╣");
    print("║ 空调快捷控制                          ║");
    print("║  temp <16-30> / temp+ / temp-         ║");
    print("║  fan <0-3> / fan+ / fan-              ║");
    print("║  swing on/off / mode <0-4>            ║");
    print("║  off / setac <t><m><f>[sw][pw]        ║");
    print("╠══════════════════════════════════════╣");
    print("║ IR 输出选择                           ║");
    print("║  ir int/ext/status                    ║");
    print("╠══════════════════════════════════════╣");
    print("║ IR 学习                               ║");
    print("║  learn / learn save <名称>            ║");
    print("║  learn cancel/stop/list               ║");
    print("║  learn play <id> / learn delete <id>  ║");
    print("╠══════════════════════════════════════╣");
    print("║ TV/Category                           ║");
    print("║  settv <keycode> / setcat <c> <s>     ║");
    print("╚══════════════════════════════════════╝");
}

} // namespace services

namespace services {

// TCP 模式 B (兼容 upload_bins.py)
void WebTerminalService::handleTcpLine(const std::string& line) {
    if (!tcpClient || !tcpClient->connected()) return;
    if (line.rfind("a_hello", 0) == 0) {
        tcpClient->println("e_hello");
        return;
    }
    if (line.rfind("a_bin,", 0) == 0) {
        // a_bin,<cat>,<subcat>,<b64len>,<b64data>
        std::string s = line.substr(6);
        size_t c1 = s.find(','), c2 = s.find(',', c1+1), c3 = s.find(',', c2+1);
        if (c1 == std::string::npos || c2 == std::string::npos || c3 == std::string::npos) {
            tcpClient->println("e_error");
            return;
        }
        int cat    = atoi(s.substr(0, c1).c_str());
        int subcat = atoi(s.substr(c1+1, c2-c1-1).c_str());
        int b64len = atoi(s.substr(c2+1, c3-c2-1).c_str());
        std::string b64data = s.substr(c3+1);
        if (b64len != (int)b64data.size()) { tcpClient->println("e_error"); return; }

        int decLen = base64_dec_len((char*)b64data.c_str(), b64len);
        uint8_t* buf = (uint8_t*)malloc(decLen);
        if (!buf) { tcpClient->println("e_error"); return; }
        base64_decode((char*)buf, (char*)b64data.c_str(), b64len);

        // 直接 ir_binary_open (临时, 不影响 SD 卡列表)
        // ir_binary_open / ir_close 已在 IRextService.h 通过 extern "C" 包含
        ir_close();
        if (ir_binary_open(cat, subcat, buf, decLen) == IR_DECODE_FAILED) {
            free(buf);
            tcpClient->println("e_error");
            return;
        }
        free(buf);
        print("[TCP] bin 加载成功 cat=%d sub=%d size=%d", cat, subcat, decLen);
        tcpClient->println("e_bin");
        return;
    }
    if (line.rfind("a_control,", 0) == 0) {
        std::string s = line.substr(10);
        size_t c1 = s.find(',');
        if (c1 == std::string::npos) { tcpClient->println("e_failed"); return; }
        int b64len = atoi(s.substr(0, c1).c_str());
        std::string b64data = s.substr(c1+1);

        int jsonLen = base64_dec_len((char*)b64data.c_str(), b64len);
        char* jsonStr = (char*)malloc(jsonLen + 1);
        if (!jsonStr) { tcpClient->println("e_failed"); return; }
        base64_decode(jsonStr, (char*)b64data.c_str(), b64len);
        jsonStr[jsonLen] = 0;

        JsonDocument doc;
        if (deserializeJson(doc, jsonStr) == DeserializationError::Ok) {
            int kc = doc["keyCode"] | 0;
            if (doc.containsKey("acStatus")) {
                auto& ac = irext->getAcStatus();
                ac.temp   = (doc["acStatus"]["acTemp"] | 10) + 16;
                ac.mode   = doc["acStatus"]["acMode"]  | 0;
                ac.fan    = doc["acStatus"]["acWindSpeed"] | 0;
                ac.power  = 0;
                ac.funcCode = 0;
            } else {
                irext->setTvMode(kc);
            }
        }
        free(jsonStr);

        bool ok = irext->sendCurrent();
        print("[TCP] 控制指令 → %s", ok ? "OK" : "FAIL");
        tcpClient->println(ok ? "e_success" : "e_failed");
        return;
    }
    if (line.rfind("a_error", 0) == 0) {
        tcpClient->stop();
    }
}

} // namespace services

namespace services {

// Web 终端 HTML (黑底绿字, 项目2 UI 改造, 适配 CardputerADV)
static const char WEB_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CardputerADV Terminal</title>
<style>
  *{box-sizing:border-box;margin:0;padding:0}
  body{background:#0d0d0d;color:#00ff41;font-family:'Courier New',monospace;height:100vh;display:flex;flex-direction:column}
  #header{padding:6px 12px;border-bottom:1px solid #00ff4133;display:flex;align-items:center;gap:12px;flex-shrink:0}
  #header h1{font-size:14px;letter-spacing:2px;color:#00ff41}
  #dot{width:8px;height:8px;border-radius:50%;background:#ff3333;flex-shrink:0}
  #dot.on{background:#00ff41;box-shadow:0 0 6px #00ff41}
  #term{flex:1;overflow-y:auto;padding:10px 14px;line-height:1.55;font-size:13px;white-space:pre-wrap;word-break:break-all}
  #inputrow{display:flex;border-top:1px solid #00ff4133;flex-shrink:0}
  #prompt{padding:8px 10px;color:#00ff41;flex-shrink:0;font-size:13px;align-self:center}
  #inp{flex:1;background:transparent;border:none;color:#00ff41;font-family:inherit;font-size:13px;padding:8px 4px;outline:none;caret-color:#00ff41}
  #sendbtn{padding:8px 16px;background:#003300;border:none;color:#00ff41;cursor:pointer;font-family:inherit;font-size:13px;border-left:1px solid #00ff4133}
  #sendbtn:active{background:#005500}
  .sys{color:#888}
  .hit{color:#ffff00;font-weight:bold}
  .err{color:#ff5555}
  #shortcuts{display:flex;gap:6px;padding:6px 12px;border-bottom:1px solid #00ff4133;flex-wrap:wrap;flex-shrink:0}
  .sc{padding:4px 10px;background:#001a00;border:1px solid #00ff4155;color:#00ff41;cursor:pointer;font-size:11px;border-radius:2px}
  .sc:active{background:#003300}
  #ctrlpanel{padding:6px 12px;border-bottom:1px solid #00ff4133;flex-shrink:0;display:flex;flex-direction:column;gap:5px}
  .ctrlrow{display:flex;align-items:center;gap:5px;flex-wrap:wrap}
  .clabel{font-size:11px;color:#669966;width:36px;flex-shrink:0}
  .cb{padding:3px 9px;background:#001a00;border:1px solid #00ff4133;color:#00cc33;cursor:pointer;font-size:11px;border-radius:2px;white-space:nowrap}
  .cb:active,.cb.active{background:#00ff41;color:#000;border-color:#00ff41}
  .cb.danger{border-color:#ff555555;color:#ff8888}
  .cb.danger:active{background:#ff3333;color:#fff}
  #learnpanel{padding:6px 12px;border-bottom:1px solid #00ff4133;flex-shrink:0;display:none;flex-direction:column;gap:5px}
  .lb{padding:3px 9px;background:#001a00;border:1px solid #ffaa0055;color:#ffaa00;cursor:pointer;font-size:11px;border-radius:2px;white-space:nowrap}
  .lb:active{background:#ffaa00;color:#000}
  .linput{background:#001a00;border:1px solid #ffaa0055;color:#ffaa00;font-family:inherit;font-size:11px;padding:3px 6px;width:90px;outline:none;caret-color:#ffaa00}
</style>
</head>
<body>
<div id="header">
  <div id="dot"></div>
  <h1>▶ CardputerADV Terminal</h1>
</div>
<div id="shortcuts">
  <button class="sc" onclick="send('start')">▶ start</button>
  <button class="sc" onclick="send('next')">⏭ next</button>
  <button class="sc" onclick="send('hit')">🎯 hit</button>
  <button class="sc" onclick="send('resend')">↺ resend</button>
  <button class="sc" onclick="send('skip')">⏩ skip</button>
  <button class="sc" onclick="send('status')">ℹ status</button>
  <button class="sc" onclick="send('list')">📋 list</button>
  <button class="sc" onclick="send('help')">? help</button>
</div>
<div id="ctrlpanel">
  <div class="ctrlrow" style="border-bottom:1px solid #00ff4122;padding-bottom:3px;margin-bottom:2px">
    <span class="clabel">IR输出</span>
    <button class="cb active" id="btnIrInt" onclick="setIrOutput('int')">内部</button>
    <button class="cb" id="btnIrExt" onclick="setIrOutput('ext')">外部</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel">电源</span>
    <button class="cb" onclick="send('resend')">开机</button>
    <button class="cb danger" onclick="send('off')">关机</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel">温度</span>
    <button class="cb" onclick="send('temp-')">－</button>
    <button class="cb" id="btnTemp" onclick="">26℃</button>
    <button class="cb" onclick="send('temp+')">＋</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel">模式</span>
    <button class="cb" onclick="setMode(0)">制冷</button>
    <button class="cb" onclick="setMode(1)">制热</button>
    <button class="cb" onclick="setMode(2)">自动</button>
    <button class="cb" onclick="setMode(3)">送风</button>
    <button class="cb" onclick="setMode(4)">除湿</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel">风速</span>
    <button class="cb" onclick="setFan(0)">自动</button>
    <button class="cb" onclick="setFan(1)">低</button>
    <button class="cb" onclick="setFan(2)">中</button>
    <button class="cb" onclick="setFan(3)">高</button>
    <button class="cb" style="margin-left:8px" onclick="send('fan-')">－</button>
    <button class="cb" onclick="send('fan+')">＋</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel">扫风</span>
    <button class="cb" id="btnSwingOn"  onclick="send('swing on')">摆动开</button>
    <button class="cb" id="btnSwingOff" onclick="send('swing off')">固定</button>
  </div>
</div>
<div id="learnpanel">
  <div class="ctrlrow">
    <span class="clabel" style="color:#ffaa00;width:36px">学习</span>
    <button class="lb" onclick="send('learn')">开始</button>
    <button class="lb" onclick="send('learn stop')">停止</button>
    <button class="lb" onclick="send('learn cancel')">取消</button>
    <input class="linput" id="learnName" type="text" placeholder="名称">
    <button class="lb" onclick="saveLearn()">保存</button>
    <button class="lb" onclick="send('learn list')">列表</button>
  </div>
  <div class="ctrlrow">
    <span class="clabel" style="color:#ffaa00;width:36px"></span>
    <span style="font-size:10px;color:#887744">ID:</span>
    <input class="linput" id="learnPlayId" type="text" placeholder="编号" style="width:50px">
    <button class="lb" onclick="playLearn()">发射</button>
    <button class="lb" onclick="deleteLearn()">删除</button>
  </div>
</div>
<div id="term"></div>
<div id="inputrow">
  <span id="prompt">adv $</span>
  <input id="inp" type="text" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" placeholder="输入命令...">
  <button id="sendbtn" onclick="sendInput()">发送</button>
</div>
<script>
const term=document.getElementById('term');
const inp=document.getElementById('inp');
const dot=document.getElementById('dot');
let ws,hist=[],histIdx=-1;
function append(text,cls){
  text.split('\n').forEach(line=>{
    if(!line.length)return;
    const d=document.createElement('div');
    if(cls)d.className=cls;
    else if(line.includes('🎯')||line.includes('✓'))d.className='hit';
    else if(line.includes('[E]')||line.includes('FAIL'))d.className='err';
    else if(line.startsWith('>'))d.style.color='#88ff88';
    d.textContent=line;
    term.appendChild(d);
  });
  term.scrollTop=term.scrollHeight;
}
function send(cmd){
  if(ws&&ws.readyState===1)ws.send(cmd);
  else append('[离线] 未连接','err');
}
function setMode(m){send('mode '+m);}
function setFan(f){send('fan '+f);}
function setIrOutput(mode){
  if(mode==='int'){send('ir internal');document.getElementById('btnIrInt').classList.add('active');document.getElementById('btnIrExt').classList.remove('active');}
  else{send('ir external');document.getElementById('btnIrExt').classList.add('active');document.getElementById('btnIrInt').classList.remove('active');}
}
function saveLearn(){
  const n=document.getElementById('learnName').value.trim();
  if(!n){append('[提示] 请输入名称','sys');return;}
  send('learn save '+n);
}
function playLearn(){
  const id=document.getElementById('learnPlayId').value.trim();
  if(!id){append('[提示] 请输入ID','sys');return;}
  send('learn play '+id);
}
function deleteLearn(){
  const id=document.getElementById('learnPlayId').value.trim();
  if(!id){append('[提示] 请输入ID','sys');return;}
  send('learn delete '+id);
}
function syncPanel(text){
  let m;
  if((m=text.match(/温度\s*→?\s*(\d+)℃/))||(m=text.match(/AC.*?(\d+)℃/))){
    document.getElementById('btnTemp').textContent=m[1]+'℃';
  }
  if(text.includes('摆动开')){document.getElementById('btnSwingOn').classList.add('active');document.getElementById('btnSwingOff').classList.remove('active');}
  else if(text.includes('固定(关)')||text.includes('扫风:关')){document.getElementById('btnSwingOff').classList.add('active');document.getElementById('btnSwingOn').classList.remove('active');}
  if(text.includes('IR 输出切换为: 内部')){document.getElementById('btnIrInt').classList.add('active');document.getElementById('btnIrExt').classList.remove('active');}
  else if(text.includes('IR 输出切换为: 外部')){document.getElementById('btnIrExt').classList.add('active');document.getElementById('btnIrInt').classList.remove('active');}
  if(text.includes('[LEARN] 学习模式已开启')){document.getElementById('learnpanel').style.display='flex';document.getElementById('learnName').placeholder='等待捕获...';}
  else if(text.includes('30秒')||text.includes('学习模式已关闭')||text.includes('已保存:')){document.getElementById('learnpanel').style.display='none';}
  else if(text.includes('[LEARN] 捕获')){document.getElementById('learnName').placeholder='输入名称后保存';}
}
function sendInput(){
  const v=inp.value.trim();if(!v)return;
  hist.unshift(v);histIdx=-1;inp.value='';send(v);
}
inp.addEventListener('keydown',e=>{
  if(e.key==='Enter'){sendInput();return;}
  if(e.key==='ArrowUp'){histIdx=Math.min(histIdx+1,hist.length-1);inp.value=hist[histIdx]||'';}
  if(e.key==='ArrowDown'){histIdx=Math.max(histIdx-1,-1);inp.value=histIdx<0?'':hist[histIdx];}
});
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{dot.className='on';append('─── 已连接 CardputerADV ───','sys');ws.send('status');};
  ws.onmessage=e=>{append(e.data);syncPanel(e.data);};
  ws.onclose=()=>{dot.className='';append('─── 连接断开, 3s 后重连 ───','sys');setTimeout(connect,3000);};
  ws.onerror=()=>ws.close();
}
connect();
</script>
</body>
</html>
)rawhtml";

void WebTerminalService::begin() {
    if (initialized) return;
    if (!globalContext.getWebEnabled()) return;

    // 动态创建网络对象 (此时 WiFi 已可安全初始化, 不像静态对象在 main 前构造会崩)
    if (!webServer) webServer = new AsyncWebServer(WEB_HTTP_PORT);
    if (!ws)        ws        = new AsyncWebSocket("/ws");
    if (!dnsServer) dnsServer = new DNSServer();
    if (!tcpServer) tcpServer = new WiFiServer(WEB_TCP_PORT);
    if (!tcpClient) tcpClient = new WiFiClient();

    // SoftAP
    IPAddress apIP(192, 168, 4, 1);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    WiFi.softAP(WEB_AP_SSID, WEB_AP_PASS);
    print("[*] AP started  SSID: %s  IP: %s", WEB_AP_SSID, WiFi.softAPIP().toString().c_str());

    // DNS Captive Portal
    dnsServer->start(WEB_DNS_PORT, "*", apIP);

    // WebSocket
    ws->onEvent([](AsyncWebSocket* server, AsyncWebSocketClient* client,
                  AwsEventType type, void* arg, uint8_t* data, size_t len) {
        if (type == WS_EVT_CONNECT) {
            client->text("--- CardputerADV connected ---\n");
        } else if (type == WS_EVT_DATA) {
            std::string cmd((const char*)data, len);
            if (sInstance) sInstance->handleCommand(cmd);
        }
    });
    webServer->addHandler(ws);

    // HTTP 路由
    webServer->on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send(200, "text/html", WEB_HTML);
    });
    auto redirect = [](AsyncWebServerRequest* req) { req->redirect("http://192.168.4.1/"); };
    webServer->on("/generate_204",        HTTP_GET, redirect);
    webServer->on("/hotspot-detect.html", HTTP_GET, redirect);
    webServer->on("/ncsi.txt",            HTTP_GET, redirect);
    webServer->on("/connecttest.txt",     HTTP_GET, redirect);
    webServer->onNotFound([](AsyncWebServerRequest* req) { req->redirect("http://192.168.4.1/"); });

    webServer->begin();
    print("[*] Web terminal: http://192.168.4.1");

    if (globalContext.getTcpEnabled()) {
        tcpServer->begin();
        print("[*] TCP port: %d (mode B)", WEB_TCP_PORT);
    }

    initialized = true;
}

void WebTerminalService::loop() {
    if (!initialized) return;
    if (dnsServer) dnsServer->processNextRequest();
    if (ws)        ws->cleanupClients();

    // 串口命令
    static std::string serialBuf;
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (!serialBuf.empty()) {
                handleCommand(serialBuf);
                serialBuf.clear();
            }
        } else {
            serialBuf += c;
        }
    }

    // TCP 模式 B
    if (globalContext.getTcpEnabled() && tcpServer && tcpClient) {
        if (!tcpClient->connected()) {
            *tcpClient = tcpServer->available();
            if (tcpClient->connected()) {
                print("[TCP] client connected: %s", tcpClient->remoteIP().toString().c_str());
                tcpClient->println("e_hello");
            }
        }
        if (tcpClient->connected() && tcpClient->available()) {
            String raw = tcpClient->readStringUntil('\n');
            std::string line(raw.c_str());
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            if (!line.empty()) handleTcpLine(line);
        }
    }
}

} // namespace services
