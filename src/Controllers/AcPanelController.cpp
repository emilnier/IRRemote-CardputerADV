#include "AcPanelController.h"

namespace controllers {

AcPanelController::AcPanelController(CardputerView& display, CardputerInput& input,
                                     IRextService& irext, AcPanelSelection& acSel)
    : display(display), input(input), irext(irext), acSelection(acSel) {}

void AcPanelController::handleAcPanel() {
    acSelection.select(irext);
}

} // namespace controllers
