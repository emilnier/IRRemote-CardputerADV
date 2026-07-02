#include "GlobalContext.h"

namespace contexts {

GlobalContext& GlobalContext::getInstance() {
    static GlobalContext instance;
    return instance;
}

GlobalContext::GlobalContext() = default;

std::string GlobalContext::getAppName() const { return appName; }
void GlobalContext::setAppName(const std::string& appName) { this->appName = appName; }

int GlobalContext::getMaxFavorites() const { return maxFavorites; }
void GlobalContext::setMaxFavorites(int v) { maxFavorites = v; }

int GlobalContext::getProtocolCount() const { return protocolCount; }
void GlobalContext::setProtocolCount(int v) { protocolCount = v; }

int GlobalContext::getManufacturerCount() const { return manufacturerCount; }
void GlobalContext::setManufacturerCount(int v) { manufacturerCount = v; }

int GlobalContext::getMaxInputCharCount() const { return maxInputCharCount; }
void GlobalContext::setMaxInputCharCount(int v) { maxInputCharCount = v; }

int GlobalContext::getLedPin() const { return ledPin; }
void GlobalContext::setLedPin(int v) { ledPin = v; }

int GlobalContext::getIrTxPin() const { return irTxPin; }
void GlobalContext::setIrTxPin(int v) { irTxPin = v; }

int GlobalContext::getSdCardCSPin() const { return sdCardCSPin; }
void GlobalContext::setSdCardCSPin(int v) { sdCardCSPin = v; }

int GlobalContext::getSdCardMISOPin() const { return sdCardMISOPin; }
void GlobalContext::setSdCardMISOPin(int v) { sdCardMISOPin = v; }

int GlobalContext::getSdCardMOSIPin() const { return sdCardMOSIPin; }
void GlobalContext::setSdCardMOSIPin(int v) { sdCardMOSIPin = v; }

int GlobalContext::getSdCardCLKPin() const { return sdCardCLKPin; }
void GlobalContext::setSdCardCLKPin(int v) { sdCardCLKPin = v; }

int GlobalContext::getFileCacheLimit() const { return fileCacheLimit; }
void GlobalContext::setFileCacheLimit(int v) { fileCacheLimit = v; }

int GlobalContext::getFileCountLimit() const { return fileCountLimit; }
void GlobalContext::setFileCountLimit(int v) { fileCountLimit = v; }

// ─── IRext/Learn/Web 整合新增 ───
int GlobalContext::getIrTxExternalPin() const { return irTxExternalPin; }
void GlobalContext::setIrTxExternalPin(int v) { irTxExternalPin = v; }

int GlobalContext::getIrRxPin() const { return irRxPin; }
void GlobalContext::setIrRxPin(int v) { irRxPin = v; }

int GlobalContext::getIrOutputMode() const { return irOutputMode; }
void GlobalContext::setIrOutputMode(int v) { irOutputMode = v; }

int GlobalContext::getActiveIrTxPin() const {
    return (irOutputMode == 1) ? irTxExternalPin : irTxPin;
}

bool GlobalContext::getWebEnabled() const { return webEnabled; }
void GlobalContext::setWebEnabled(bool v) { webEnabled = v; }

bool GlobalContext::getTcpEnabled() const { return tcpEnabled; }
void GlobalContext::setTcpEnabled(bool v) { tcpEnabled = v; }

bool GlobalContext::getSdMounted() const { return sdMounted; }
void GlobalContext::setSdMounted(bool v) { sdMounted = v; }

} // namespace contexts
