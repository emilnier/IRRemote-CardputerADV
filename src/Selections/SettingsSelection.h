#ifndef SETTINGS_SELECTION_H
#define SETTINGS_SELECTION_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Contexts/GlobalContext.h>
#include <Services/SdConfigService.h>
#include <Selections/StringPromptSelection.h>

using namespace views;
using namespace inputs;
using namespace contexts;
using namespace services;

namespace selections {

// SettingsSelection — 设置菜单
// 项目:
//   0  IR Output: Internal/External  (切换)
//   1  IR Tx Pin (Internal):    GPIO44
//   2  IR Tx Pin (External):    GPIO6
//   3  IR Rx Pin:               GPIO39
//   4  Web Terminal:            ON/OFF
//   5  TCP Mode B:              ON/OFF
//   6  Save Config to SD
//   7  View Status
//   8  Back
class SettingsSelection {
public:
    SettingsSelection(CardputerView& display, CardputerInput& input);
    void select(SdConfigService& configSvc);

private:
    CardputerView& display;
    CardputerInput& input;
    GlobalContext& globalContext = GlobalContext::getInstance();
    StringPromptSelection stringPrompt;

    int focusIdx = 0;

    void render();
    void renderStatus();
    int  promptInt(const char* title, int defaultVal, int minVal, int maxVal);
};

} // namespace selections

#endif // SETTINGS_SELECTION_H
