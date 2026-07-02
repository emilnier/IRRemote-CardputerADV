#ifndef SETTINGS_CONTROLLER_H
#define SETTINGS_CONTROLLER_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Services/SdConfigService.h>
#include <Selections/SettingsSelection.h>

using namespace views;
using namespace inputs;
using namespace services;
using namespace selections;

namespace controllers {

class SettingsController {
public:
    SettingsController(CardputerView& display, CardputerInput& input,
                      SdConfigService& config, SettingsSelection& settingsSel);
    void handleSettings();

private:
    CardputerView& display;
    CardputerInput& input;
    SdConfigService& configService;
    SettingsSelection& settingsSelection;
};

} // namespace controllers

#endif // SETTINGS_CONTROLLER_H
