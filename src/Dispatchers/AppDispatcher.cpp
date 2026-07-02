#include "AppDispatcher.h"

namespace dispatchers {

AppDispatcher::AppDispatcher(CardputerView& display, CardputerInput& input)
    : display(display),
      input(input),
      globalContext(GlobalContext::getInstance()),
      selectionContext(SelectionContext::getInstance()),

      modeSelection(display, input),
      remoteSelection(display, input),
      filepathSelection(display, input),
      remoteCommandSelection(display, input),
      fileRemoteCommandSelection(display, input),
      productSelection(display, input),
      manufacturerSelection(display, input),
      scanSelection(display, input),
      irextSelection(display, input),
      learnSelection(display, input),
      acPanelSelection(display, input),
      settingsSelection(display, input),

      manufacturerRepository(),
      productRepository(),
      remoteRepository(),
      protocolRepository(),

      manufacturerService(),
      productService(productRepository),
      remoteService(remoteRepository),
      fileService(protocolRepository),
      sdService(),
      infraredService(protocolRepository),
      sdConfigService(),
      irextService(),
      learnService(),
      webTerminalService(),

      modeController(display, input, modeSelection),
      remoteController(display, input, remoteService, productService, manufacturerService,
                       fileService, sdService, remoteSelection, filepathSelection),
      productController(display, input, productService, productSelection),
      commandController(display, input, remoteService, productService, infraredService, ledService,
                        remoteCommandSelection, fileRemoteCommandSelection),
      scanController(display, input, productService, remoteService, infraredService, scanSelection),
      irextController(display, input, irextService, irextSelection),
      learnController(display, input, learnService, learnSelection),
      acPanelController(display, input, irextService, acPanelSelection),
      settingsController(display, input, sdConfigService, settingsSelection),

      manufacturerController(manufacturerService, manufacturerSelection) {}

void AppDispatcher::setup() {
    Serial.println("[SETUP] display.initialise()");
    display.initialise();

    Serial.println("[SETUP] sdConfigService.begin()");
    bool sdOk = sdConfigService.begin();
    Serial.printf("[SETUP] SD mount: %s\n", sdOk ? "OK" : "FAILED");

    Serial.println("[SETUP] sdConfigService.loadConfig()");
    sdConfigService.loadConfig();

    Serial.println("[SETUP] infraredService.begin()");
    infraredService.begin();

    Serial.println("[SETUP] irextService.begin()");
    irextService.begin();

    Serial.println("[SETUP] irextService.loadBinList()");
    irextService.loadBinList();

    Serial.println("[SETUP] learnService.begin()");
    learnService.begin();

    Serial.println("[SETUP] webTerminalService.bind()");
    webTerminalService.bind(&irextService, &learnService);

    if (globalContext.getWebEnabled()) {
        Serial.println("[SETUP] webTerminalService.begin()");
        webTerminalService.begin();
        Serial.println("[SETUP] web started");
    } else {
        Serial.println("[SETUP] web disabled by config");
    }
    Serial.println("[SETUP] all done");
}

void AppDispatcher::run() {
    while (true) {
        // 每次 loop 处理 Web 终端事务 (DNS/WebSocket/TCP/串口)
        webTerminalService.loop();

        // 学习模式接收轮询 (TFT 操作中也可能在学习)
        if (learnService.isLearning()) {
            learnService.pollReceiver();
        }

        if (!selectionContext.getIsModeSelected()) {
            modeController.handleModeSelection();
        }
        else if (selectionContext.getCurrentSelectedMode() == SelectionModeEnum::IREXT) {
            irextController.handleIRextEnumeration();
            // 退出后重置 mode 选择, 回主菜单
            selectionContext.setIsModeSelected(false);
        }
        else if (selectionContext.getCurrentSelectedMode() == SelectionModeEnum::LEARN) {
            learnController.handleIRLearn();
            selectionContext.setIsModeSelected(false);
        }
        else if (selectionContext.getCurrentSelectedMode() == SelectionModeEnum::AC_PANEL) {
            acPanelController.handleAcPanel();
            selectionContext.setIsModeSelected(false);
        }
        else if (selectionContext.getCurrentSelectedMode() == SelectionModeEnum::SETTINGS) {
            settingsController.handleSettings();
            selectionContext.setIsModeSelected(false);
        }
        else if (!selectionContext.getIsFileRemoteSelected() && selectionContext.getCurrentSelectedMode() == SelectionModeEnum::FILES) {
            remoteController.handleFileRemoteSelection();
        }
        else if (selectionContext.getIsFileRemoteSelected() && selectionContext.getCurrentSelectedMode() == SelectionModeEnum::FILES) {
            commandController.handleFileRemoteCommandSelection();
        }
        else if (!selectionContext.getIsManufacturerSelected() && selectionContext.getCurrentSelectedMode() != SelectionModeEnum::FAVORITES) {
            manufacturerController.handleManufacturerSelection(selectionContext.getCurrentSelectedMode() == SelectionModeEnum::SCAN);
        }
        else if (selectionContext.getCurrentSelectedMode() == SelectionModeEnum::SCAN) {
            scanController.handleScanSelection();
        }
        else if (!selectionContext.getIsProductSelected() && selectionContext.getCurrentSelectedMode() != SelectionModeEnum::SCAN) {
            productController.handleProductSelection();
        }
        else if (!selectionContext.getIsRemoteSelected()) {
            remoteController.handleRemoteSelection();
        }
        else if (selectionContext.getIsRemoteSelected()) {
            commandController.handleRemoteCommandSelection();
        }
    }
}

} // namespace dispatchers
