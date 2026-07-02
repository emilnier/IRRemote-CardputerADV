#include "IRLearnController.h"

namespace controllers {

IRLearnController::IRLearnController(CardputerView& display, CardputerInput& input,
                                     IRLearnService& learn, IRLearnSelection& learnSel)
    : display(display), input(input), learn(learn), learnSelection(learnSel) {}

void IRLearnController::handleIRLearn() {
    learnSelection.select(learn);
}

} // namespace controllers
