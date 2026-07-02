#include "SettingsController.h"

namespace controllers {

SettingsController::SettingsController(CardputerView& display, CardputerInput& input,
                                       SdConfigService& config, SettingsSelection& settingsSel)
    : display(display), input(input), configService(config), settingsSelection(settingsSel) {}

void SettingsController::handleSettings() {
    settingsSelection.select(configService);
}

} // namespace controllers
