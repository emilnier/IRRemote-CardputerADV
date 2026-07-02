#ifndef AC_PANEL_CONTROLLER_H
#define AC_PANEL_CONTROLLER_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Services/IRextService.h>
#include <Selections/AcPanelSelection.h>

using namespace views;
using namespace inputs;
using namespace services;
using namespace selections;

namespace controllers {

class AcPanelController {
public:
    AcPanelController(CardputerView& display, CardputerInput& input,
                      IRextService& irext, AcPanelSelection& acSel);
    void handleAcPanel();

private:
    CardputerView& display;
    CardputerInput& input;
    IRextService& irext;
    AcPanelSelection& acSelection;
};

} // namespace controllers

#endif // AC_PANEL_CONTROLLER_H
