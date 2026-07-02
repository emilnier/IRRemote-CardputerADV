#ifndef WEB_TERMINAL_SERVICE_H
#define WEB_TERMINAL_SERVICE_H

#include <Contexts/GlobalContext.h>
#include <Services/IRextService.h>
#include <Services/IRLearnService.h>
#include <Services/InfraredService.h>
#include <vector>
#include <string>
#include <functional>

namespace services {

// WebTerminalService — 黑底绿字 Web 终端 + SoftAP + WebSocket
// 职责:
//   1. 启动 SoftAP "CardputerADV"
//   2. 提供 Web 终端页面 (项目2黑底绿字 UI 改造)
//   3. WebSocket 双向命令 (与 TFT 共享命令系统)
//   4. TCP 模式 B (兼容 upload_bins.py)
//   5. Captive Portal 重定向
class WebTerminalService {
public:
    WebTerminalService();

    // 注入依赖
    void bind(IRextService* irext, IRLearnService* learn);

    // 启动 SoftAP + Web + TCP
    void begin();

    // loop 中调用 (处理 DNS / WebSocket 清理 / TCP / 串口命令)
    void loop();

    // 终端输出 (广播到 WebSocket + 串口 + 历史缓冲)
    void print(const char* fmt, ...);

    // 广播已学码列表更新 (供 Web UI 同步)
    void broadcastLearnList();

    // 广播 AC 状态 (供 Web UI 同步)
    void broadcastAcStatus();

    // 广播枚举状态
    void broadcastEnumStatus();

private:
    contexts::GlobalContext& globalContext;
    IRextService*  irext = nullptr;
    IRLearnService* learn = nullptr;

    bool initialized = false;

    // 终端历史
    std::vector<std::string> termLog;

    // 处理命令 (来自 WebSocket / 串口 / TCP)
    void handleCommand(const std::string& cmd);

    // 命令分支
    void cmdEnum(const std::string& cmd);
    void cmdAc(const std::string& cmd);
    void cmdLearn(const std::string& lower, const std::string& cmd);
    void cmdIr(const std::string& cmd);
    void cmdStatus();
    void cmdHelp();
    void cmdList();

    // TCP 模式 B
    void handleTcpLine(const std::string& line);

    // 状态字符串
    std::string enumStateStr();

    // 全局单例访问 (供 WebSocket 静态 lambda 转发命令)
    static WebTerminalService* getInstance();
    static WebTerminalService* sInstance;
};

} // namespace services

#endif // WEB_TERMINAL_SERVICE_H
