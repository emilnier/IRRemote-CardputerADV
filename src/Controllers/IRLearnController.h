#ifndef IR_LEARN_CONTROLLER_H
#define IR_LEARN_CONTROLLER_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Services/IRLearnService.h>
#include <Selections/IRLearnSelection.h>

using namespace views;
using namespace inputs;
using namespace services;
using namespace selections;

namespace controllers {

class IRLearnController {
public:
    IRLearnController(CardputerView& display, CardputerInput& input,
                      IRLearnService& learn, IRLearnSelection& learnSel);
    void handleIRLearn();

private:
    CardputerView& display;
    CardputerInput& input;
    IRLearnService& learn;
    IRLearnSelection& learnSelection;
};

} // namespace controllers

#endif // IR_LEARN_CONTROLLER_H
