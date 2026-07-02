#ifndef AC_PANEL_SELECTION_H
#define AC_PANEL_SELECTION_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Contexts/GlobalContext.h>
#include <Services/IRextService.h>

using namespace views;
using namespace inputs;
using namespace contexts;
using namespace services;

namespace selections {

// AcPanelSelection — TFT 全屏空调面板
// 大字温度显示 + 模式/风速/扫风/电源按键
// 操作:
//   ←→  切换当前选中项 (温度/模式/风速/扫风/电源/发送)
//   ↑↓  调整当前项的值
//   OK  发射当前 AC 状态
//   ←(长按返回/KEY_RETURN) 退出
class AcPanelSelection {
public:
    AcPanelSelection(CardputerView& display, CardputerInput& input);
    void select(IRextService& irext);

private:
    CardputerView& display;
    CardputerInput& input;
    GlobalContext& globalContext = GlobalContext::getInstance();

    // 当前选中项: 0温度 1模式 2风速 3扫风 4电源
    int  focusItem = 0;

    void render(IRextService& irext);
    const char* modeName(int m);
    const char* fanName(int f);
};

} // namespace selections

#endif // AC_PANEL_SELECTION_H
