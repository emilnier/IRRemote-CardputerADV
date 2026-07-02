#ifndef IR_LEARN_SELECTION_H
#define IR_LEARN_SELECTION_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Contexts/GlobalContext.h>
#include <Services/IRLearnService.h>
#include <Selections/StringPromptSelection.h>

using namespace views;
using namespace inputs;
using namespace contexts;
using namespace services;

namespace selections {

// IRLearnSelection — 红外码学习界面
// 操作流程:
//   1. 选择 "Start Learn" 进入学习模式 (TFT 显示倒计时)
//   2. 捕获后输入名称保存
//   3. 列表中可选: 发射 / 删除
// 菜单项:
//   - Start Learn  (开始学习)
//   - [已学码列表] (按 OK 发射, 按 SPACE 删除)
class IRLearnSelection {
public:
    IRLearnSelection(CardputerView& display, CardputerInput& input);
    void select(IRLearnService& learn);

private:
    CardputerView& display;
    CardputerInput& input;
    GlobalContext& globalContext = GlobalContext::getInstance();
    StringPromptSelection stringPrompt;

    enum Phase { MENU, LEARNING, CAPTURED, NAMING };
    void renderMenu(IRLearnService& learn, int scrollIdx, int selIdx);
    void renderLearning(IRLearnService& learn, int remainSec);
    void renderCaptured(IRLearnService& learn);
};

} // namespace selections

#endif // IR_LEARN_SELECTION_H
