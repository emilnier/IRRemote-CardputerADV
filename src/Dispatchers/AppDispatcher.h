#ifndef APP_DISPATCHER_H
#define APP_DISPATCHER_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Controllers/ManufacturerController.h>
#include <Controllers/RemoteController.h>
#include <Controllers/ScanController.h>
#include <Controllers/ProductController.h>
#include <Controllers/ModeController.h>
#include <Controllers/CommandController.h>
#include <Controllers/IRextController.h>
#include <Controllers/IRLearnController.h>
#include <Controllers/AcPanelController.h>
#include <Controllers/SettingsController.h>
#include <Repositories/ManufacturerRepository.h>
#include <Repositories/ProtocolRepository.h>
#include <Repositories/RemoteRepository.h>
#include <Repositories/ProductRepository.h>
#include <Contexts/GlobalContext.h>
#include <Contexts/SelectionContext.h>
#include <Enums/SelectionModeEnum.h>
#include <Selections/ManufacturerSelection.h>
#include <Selections/RemoteSelection.h>
#include <Selections/FileRemoteCommandSelection.h>
#include <Selections/ScanSelection.h>
#include <Selections/FilePathSelection.h>
#include <Selections/RemoteCommandSelection.h>
#include <Selections/ModeSelection.h>
#include <Selections/ProductSelection.h>
#include <Selections/IRextEnumeratorSelection.h>
#include <Selections/IRLearnSelection.h>
#include <Selections/AcPanelSelection.h>
#include <Selections/SettingsSelection.h>
#include <Services/RemoteService.h>
#include <Services/FileService.h>
#include <Services/SdService.h>
#include <Services/LedService.h>
#include <Services/InfraredService.h>
#include <Services/SdConfigService.h>
#include <Services/IRextService.h>
#include <Services/IRLearnService.h>
#include <Services/WebTerminalService.h>

using namespace controllers;
using namespace contexts;
using namespace enums;
using namespace repositories;
using namespace selections;
using namespace services;

namespace dispatchers {

class AppDispatcher {
public:
    AppDispatcher(CardputerView& display, CardputerInput& input);

    void setup();
    void run();

private:
    CardputerView& display;
    CardputerInput& input;

    GlobalContext& globalContext;
    SelectionContext& selectionContext;

    // Selections (原有)
    ModeSelection modeSelection;
    RemoteSelection remoteSelection;
    FileRemoteCommandSelection fileRemoteCommandSelection;
    RemoteCommandSelection remoteCommandSelection;
    ManufacturerSelection manufacturerSelection;
    ProductSelection productSelection;
    FilePathSelection filepathSelection;
    ScanSelection scanSelection;
    // Selections (整合新增)
    IRextEnumeratorSelection irextSelection;
    IRLearnSelection          learnSelection;
    AcPanelSelection          acPanelSelection;
    SettingsSelection         settingsSelection;

    // Repositories
    ManufacturerRepository manufacturerRepository;
    ProductRepository productRepository;
    RemoteRepository remoteRepository;
    ProtocolRepository protocolRepository;

    // Services (原有)
    ManufacturerRepository manufacturerService;
    ProductService productService;
    RemoteService remoteService;
    FileService fileService;
    SdService sdService;
    LedService ledService;
    InfraredService infraredService;
    // Services (整合新增)
    SdConfigService    sdConfigService;
    IRextService       irextService;
    IRLearnService     learnService;
    WebTerminalService webTerminalService;

    // Controllers (原有)
    ManufacturerController manufacturerController;
    ModeController modeController;
    RemoteController remoteController;
    ProductController productController;
    CommandController commandController;
    ScanController scanController;
    // Controllers (整合新增)
    IRextController    irextController;
    IRLearnController  learnController;
    AcPanelController  acPanelController;
    SettingsController settingsController;
};

} // namespace dispatchers

#endif // APP_DISPATCHER_H
