#ifndef IREXT_SERVICE_H
#define IREXT_SERVICE_H

#include <vector>
#include <string>
#include <Contexts/GlobalContext.h>

extern "C" {
  #include "ir_decode/include/ir_decode.h"
  #include "ir_decode/include/ir_ac_control.h"
  #include "ir_decode/include/ir_defs.h"
}

namespace services {

// 枚举状态
enum class IRExtEnumState { IDLE, RUNNING, PAUSED, DONE };

// 单个 .bin 文件元信息 (从 SD 卡 /IRRemote/irext_bins/ 加载)
struct IRExtBinEntry {
    std::string path;     // 完整路径
    std::string name;     // 文件名
    int cat;              // category_id (从文件名解析: cat_sub_seq.bin)
    int subcat;           // sub_category
};

// 空调参数
struct IRExtAcStatus {
    int  temp      = 26;    // 16-30 ℃
    int  mode      = 0;     // 0冷1热2自动3送风4除湿
    int  fan       = 0;     // 0自动1低2中3高
    int  swing     = 0;     // 0摆动开 1固定
    int  power     = 0;     // 0开机 1关机
    int  funcCode  = 0;     // ir_decode 第1参数 (0电源/1模式/9风速/10扫风/11固定)
};

// IRextService — IRext .bin 解码与枚举核心服务
// 职责:
//   1. 扫描 SD 卡 /IRRemote/irext_bins/*.bin 构建列表
//   2. 加载指定 bin 调用 ir_binary_open
//   3. 调用 ir_decode 生成 raw 时序并用 IrSender.sendRaw 发射
//   4. 维护枚举状态机 (IDLE/RUNNING/PAUSED/DONE) 与命中列表
//   5. 提供 AC 参数控制 (温度/模式/风速/扫风) 与 TV 按键模式
class IRextService {
public:
    IRextService();

    // 初始化 (在 setup 阶段调用)
    void begin();

    // ─── bin 列表管理 ───
    // 扫描 SD 卡 /IRRemote/irext_bins/*.bin 重建列表
    void loadBinList();

    // 获取 bin 列表
    const std::vector<IRExtBinEntry>& getBinList() const;

    // 当前是否在枚举中
    IRExtEnumState getEnumState() const;

    // 当前枚举索引
    int getEnumIndex() const;

    // 命中列表 (索引)
    const std::vector<int>& getHits() const;

    // ─── 枚举控制 ───
    void enumStart();
    void enumNext();      // 发射当前并下一条
    void enumResend();    // 重发当前
    void enumSkip();      // 跳过不发射
    void enumMarkHit();   // 标记命中
    void enumGoto(int n); // 跳到第 n 条 (1-indexed)

    // ─── 发射 ───
    // 发射当前已加载的 bin (按当前 AC/TV 模式)
    bool sendCurrent();

    // 加载指定 bin 文件
    bool loadBin(const std::string& path, int cat, int subcat);

    // ─── AC 参数 ───
    IRExtAcStatus& getAcStatus();
    void setAcTemperature(int t);
    void setAcMode(int m);
    void setAcFan(int f);
    void setAcSwing(int s);
    void setAcPower(int p);

    // TV/通用按键模式
    void setTvMode(int keycode);
    bool isAcMode() const;
    int  getKeycode() const;

    // 手动覆盖 category/sub_category
    void setCategory(int cat, int subcat);

private:
    contexts::GlobalContext& globalContext;

    std::vector<IRExtBinEntry> binList;
    IRExtEnumState  enumState = IRExtEnumState::IDLE;
    int             enumIdx   = 0;
    std::vector<int> hits;

    // IRext 内部状态
    unsigned char* binData = nullptr;
    int            binLen  = 0;
    uint16_t       rawBuf[2048];

    // 测试参数
    bool           isAc     = true;
    int            keycode  = 0;
    int            testCat  = 1;
    int            testSubcat = 1;
    IRExtAcStatus  ac;

    bool loadCurrent();
    void freeBin();
};

} // namespace services

#endif // IREXT_SERVICE_H
