#include "SdConfigService.h"
#include <SD.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include <Contexts/GlobalContext.h>

namespace services {

SdConfigService::SdConfigService()
    : globalContext(contexts::GlobalContext::getInstance()),
      sdSpi(HSPI),
      mounted(false) {}

bool SdConfigService::begin() {
    // Cardputer SD: CLK=40, MISO=39, MOSI=14, CS=12
    sdSpi.begin(
        globalContext.getSdCardCLKPin(),
        globalContext.getSdCardMISOPin(),
        globalContext.getSdCardMOSIPin(),
        globalContext.getSdCardCSPin()
    );
    delay(10);

    if (!SD.begin(globalContext.getSdCardCSPin(), sdSpi)) {
        mounted = false;
        globalContext.setSdMounted(false);
        return false;
    }
    mounted = true;
    globalContext.setSdMounted(true);
    ensureDirectories();
    return true;
}

void SdConfigService::ensureDirectories() {
    if (!mounted) return;
    // 集中根目录与子目录, 不散落 SD 卡根
    SD.mkdir(SD_ROOT_DIR);
    SD.mkdir(SD_CONFIG_DIR);
    SD.mkdir(SD_IREXT_BIN_DIR);
    SD.mkdir(SD_LEARNED_DIR);
    SD.mkdir(SD_IR_FILES_DIR);
    SD.mkdir(SD_IRDB_DIR);
}

bool SdConfigService::isMounted() const { return mounted; }

void SdConfigService::loadConfig() {
    if (!mounted) return;

    if (!SD.exists(SD_CONFIG_FILE)) {
        // 文件不存在 → 用默认值写入
        saveConfig();
        return;
    }

    File f = SD.open(SD_CONFIG_FILE, FILE_READ);
    if (!f) return;

    std::string content;
    content.reserve(f.size() + 1);
    while (f.available()) content += (char)f.read();
    f.close();

    JsonDocument doc;
    if (deserializeJson(doc, content) != DeserializationError::Ok) return;

    // IR 引脚
    if (doc.containsKey("ir_tx_pin"))        globalContext.setIrTxPin(doc["ir_tx_pin"]);
    if (doc.containsKey("ir_tx_ext_pin"))    globalContext.setIrTxExternalPin(doc["ir_tx_ext_pin"]);
    if (doc.containsKey("ir_rx_pin"))        globalContext.setIrRxPin(doc["ir_rx_pin"]);
    if (doc.containsKey("ir_output_mode"))   globalContext.setIrOutputMode(doc["ir_output_mode"]);
    // Web / TCP
    if (doc.containsKey("web_enabled"))      globalContext.setWebEnabled(doc["web_enabled"]);
    if (doc.containsKey("tcp_enabled"))      globalContext.setTcpEnabled(doc["tcp_enabled"]);
    // SD 引脚 (可选覆盖)
    if (doc.containsKey("sd_cs_pin"))        globalContext.setSdCardCSPin(doc["sd_cs_pin"]);
    if (doc.containsKey("sd_clk_pin"))       globalContext.setSdCardCLKPin(doc["sd_clk_pin"]);
    if (doc.containsKey("sd_miso_pin"))      globalContext.setSdCardMISOPin(doc["sd_miso_pin"]);
    if (doc.containsKey("sd_mosi_pin"))      globalContext.setSdCardMOSIPin(doc["sd_mosi_pin"]);
    // LED
    if (doc.containsKey("led_pin"))          globalContext.setLedPin(doc["led_pin"]);
}

void SdConfigService::saveConfig() {
    if (!mounted) return;

    JsonDocument doc;
    doc["ir_tx_pin"]       = globalContext.getIrTxPin();
    doc["ir_tx_ext_pin"]   = globalContext.getIrTxExternalPin();
    doc["ir_rx_pin"]       = globalContext.getIrRxPin();
    doc["ir_output_mode"]  = globalContext.getIrOutputMode();
    doc["web_enabled"]     = globalContext.getWebEnabled();
    doc["tcp_enabled"]     = globalContext.getTcpEnabled();
    doc["sd_cs_pin"]       = globalContext.getSdCardCSPin();
    doc["sd_clk_pin"]      = globalContext.getSdCardCLKPin();
    doc["sd_miso_pin"]     = globalContext.getSdCardMISOPin();
    doc["sd_mosi_pin"]     = globalContext.getSdCardMOSIPin();
    doc["led_pin"]         = globalContext.getLedPin();

    File f = SD.open(SD_CONFIG_FILE, FILE_WRITE);
    if (!f) return;
    serializeJson(doc, f);
    f.close();
}

} // namespace services
