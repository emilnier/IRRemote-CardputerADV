#include "IRextController.h"

namespace controllers {

IRextController::IRextController(CardputerView& display, CardputerInput& input,
                                 IRextService& irext, IRextEnumeratorSelection& irextSel)
    : display(display), input(input), irext(irext), irextSelection(irextSel) {}

void IRextController::handleIRextEnumeration() {
    irextSelection.select(irext);
}

} // namespace controllers
