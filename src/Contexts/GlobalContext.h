#ifndef GLOBAL_CONTEXT_H
#define GLOBAL_CONTEXT_H

#include <string>

namespace contexts {

// SD 卡集中数据根目录 (用户决策: /IRRemote/)
#define SD_ROOT_DIR       "/IRRemote"
#define SD_CONFIG_DIR     "/IRRemote/configs"
#define SD_CONFIG_FILE    "/IRRemote/configs/config.json"
#define SD_IREXT_BIN_DIR  "/IRRemote/irext_bins"
#define SD_LEARNED_DIR    "/IRRemote/learned"
#define SD_LEARNED_INDEX  "/IRRemote/learned/index.json"
#define SD_IR_FILES_DIR   "/IRRemote/ir_files"
#define SD_IRDB_DIR       "/IRRemote/irdb"

// Web 终端 AP 配置
#define WEB_AP_SSID       "CardputerADV"
#define WEB_AP_PASS       "12345678"
#define WEB_TCP_PORT      8080
#define WEB_HTTP_PORT     80
#define WEB_DNS_PORT      53

// IR 学习相关常量
#define LEARN_TIMEOUT_MS  30000
#define MAX_LEARNED       200

class GlobalContext {
public:
    static GlobalContext& getInstance();

    std::string getAppName() const;
    void setAppName(const std::string& appName);

    int getMaxFavorites() const;
    void setMaxFavorites(int maxFavorites);

    int getProtocolCount() const;
    void setProtocolCount(int protocolCount);

    int getManufacturerCount() const;
    void setManufacturerCount(int manufacturerCount);

    int getMaxInputCharCount() const;
    void setMaxInputCharCount(int maxInputCharCount);

    int getLedPin() const;
    void setLedPin(int ledPin);

    // 内置 IR 发送引脚 (Cardputer 板载 IR LED = GPIO44)
    int getIrTxPin() const;
    void setIrTxPin(int irTxPin);

    int getSdCardCSPin() const;
    void setSdCardCSPin(int sdCardCSPin);

    int getSdCardMISOPin() const;
    void setSdCardMISOPin(int sdCardMISOPin);

    int getSdCardMOSIPin() const;
    void setSdCardMOSIPin(int sdCardMOSIPin);

    int getSdCardCLKPin() const;
    void setSdCardCLKPin(int sdCardCLKPin);

    int getFileCacheLimit() const;
    void setFileCacheLimit(int fileCacheLimit);

    int getFileCountLimit() const;
    void setFileCountLimit(int fileCountLimit);

    // ─── IRext/Learn/Web 整合新增 ───
    // 外置 IR 发送引脚 (默认 GPIO6, 可在设置菜单改)
    int getIrTxExternalPin() const;
    void setIrTxExternalPin(int pin);

    // IR 接收引脚 (默认 GPIO39, 可在设置菜单改)
    int getIrRxPin() const;
    void setIrRxPin(int pin);

    // 当前 IR 输出选择: 0=内部, 1=外部
    int getIrOutputMode() const;
    void setIrOutputMode(int mode);

    // 当前生效的发送引脚 (根据 IrOutputMode 切换)
    int getActiveIrTxPin() const;

    // WiFi Web 终端开关 (运行时由 SettingsService 改)
    bool getWebEnabled() const;
    void setWebEnabled(bool enabled);

    // TCP 模式 B 开关
    bool getTcpEnabled() const;
    void setTcpEnabled(bool enabled);

    // SD 卡是否已挂载
    bool getSdMounted() const;
    void setSdMounted(bool mounted);

private:
    GlobalContext();

    std::string appName = "CardputerADV";
    int maxFavorites = 80;
    int protocolCount = 62;
    int manufacturerCount = 636;
    int maxInputCharCount = 14;
    int ledPin = 21;
    int irTxPin = 44;             // Cardputer 板载 IR LED
    int sdCardCSPin = 12;
    int sdCardMISOPin = 39;
    int sdCardMOSIPin = 14;
    int sdCardCLKPin = 40;
    int fileCacheLimit = 20;
    int fileCountLimit = 512;

    // 整合新增默认值 (与 SdConfigService 中默认 JSON 一致)
    int  irTxExternalPin = 6;     // 外置 IR 发送 (扩展板)
    int  irRxPin         = 39;    // IR 接收
    int  irOutputMode    = 0;     // 0=内部 1=外部
    bool webEnabled      = true;  // 默认开启 Web 终端
    bool tcpEnabled      = true;  // 默认开启 TCP 联机
    bool sdMounted       = false;
};

} // namespace contexts

#endif // GLOBAL_CONTEXT_H
