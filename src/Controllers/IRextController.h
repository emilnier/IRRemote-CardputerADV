#ifndef IREXT_CONTROLLER_H
#define IREXT_CONTROLLER_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Services/IRextService.h>
#include <Selections/IRextEnumeratorSelection.h>

using namespace views;
using namespace inputs;
using namespace services;
using namespace selections;

namespace controllers {

class IRextController {
public:
    IRextController(CardputerView& display, CardputerInput& input,
                    IRextService& irext, IRextEnumeratorSelection& irextSel);
    void handleIRextEnumeration();

private:
    CardputerView& display;
    CardputerInput& input;
    IRextService& irext;
    IRextEnumeratorSelection& irextSelection;
};

} // namespace controllers

#endif // IREXT_CONTROLLER_H
