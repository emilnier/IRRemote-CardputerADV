#ifndef SD_CONFIG_SERVICE_H
#define SD_CONFIG_SERVICE_H

#include <string>
#include <SPI.h>
#include <Contexts/GlobalContext.h>

namespace services {

// SdConfigService — 集中管理 SD 卡上 /IRRemote/configs/config.json
// 负责: 启动时加载配置填充 GlobalContext; 设置变更时保存
class SdConfigService {
public:
    SdConfigService();

    // 挂载 SD 卡并创建 /IRRemote/ 目录结构 (若不存在)
    // 返回 true 表示 SD 卡挂载成功
    bool begin();

    // 从 SD 卡加载 config.json 到 GlobalContext
    // 若文件不存在则用默认值并写入
    void loadConfig();

    // 将 GlobalContext 当前配置写入 config.json
    void saveConfig();

    // 创建 SD 卡标准目录结构 (若不存在)
    void ensureDirectories();

    // 获取 SD 卡挂载状态
    bool isMounted() const;

private:
    contexts::GlobalContext& globalContext;
    SPIClass sdSpi;          // 必须为成员变量, SD 库内部会持有引用
    bool mounted;
};

} // namespace services

#endif // SD_CONFIG_SERVICE_H
