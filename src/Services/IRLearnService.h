#ifndef IR_LEARN_SERVICE_H
#define IR_LEARN_SERVICE_H

#include <vector>
#include <string>
#include <Contexts/GlobalContext.h>

namespace services {

// 已学红外码条目
struct IRLearnedEntry {
    int         id;
    std::string name;
    std::string file;     // SD 卡上 /IRRemote/learned/ir_NNNN.raw
    uint16_t    frequency; // 默认 38000
};

// IRLearnService — 红外码学习服务
// 职责:
//   1. 进入学习模式, 启动 IrReceiver 监听
//   2. 捕获 raw 时序 (uint16_t 微秒数组), 30s 超时
//   3. 保存到 SD 卡 /IRRemote/learned/ir_NNNN.raw 与 index.json
//   4. 列表/播放/删除已学码
//   5. 提供 raw 时序给 Web 终端/外部调用
class IRLearnService {
public:
    IRLearnService();

    void begin();

    // ─── 学习流程 ───
    void startLearn();              // 进入学习模式
    void stopLearn();               // 退出学习模式
    void cancelLearn();             // 取消当前捕获
    bool isLearning() const;
    bool isCaptured() const;

    // loop 中轮询接收 (在 learnMode 时调用)
    void pollReceiver();

    // 保存当前捕获 (写入 SD + 更新 index)
    bool save(const std::string& name);

    // ─── 已学码管理 ───
    const std::vector<IRLearnedEntry>& getList() const;
    void loadIndex();               // 启动时从 SD 卡加载
    bool play(int id);              // 发射指定 ID 的已学码
    bool remove(int id);            // 删除指定 ID
    int  getCount() const;

    // 获取最近一次捕获的 raw 时序 (供 Web 终端显示)
    const std::vector<uint16_t>& getLastCaptured() const;

private:
    contexts::GlobalContext& globalContext;

    bool                    learnMode    = false;
    bool                    learnCaptured = false;
    uint16_t                learnFreq    = 38000;
    std::vector<uint16_t>   learnRawBuf;
    unsigned long           learnStartMs = 0;
    int                     nextLearnId  = 1;

    std::vector<IRLearnedEntry> learnedList;

    void saveIndex();
    bool saveRaw(const std::string& filePath, uint16_t freqHz);
};

} // namespace services

#endif // IR_LEARN_SERVICE_H
