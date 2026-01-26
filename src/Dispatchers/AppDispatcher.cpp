#include "AppDispatcher.h"


namespace dispatchers {

AppDispatcher::AppDispatcher(CardputerView& display, CardputerInput& input)
    : display(display), 
      input(input), 

      // OBJECT CREATION AND INJECTION
      
      // Contexts
      globalContext(GlobalContext::getInstance()),       // App variables
      selectionContext(SelectionContext::getInstance()), // User selection variables
      entropyContext(EntropyContext::getInstance()),     // Collect user entropy during app life cycle

      // Repositories
      walletRepository(),                            // Repository for storing and loading wallets
      
      // Services (must be initialized before selections that depend on them)
      walletService(walletRepository),               // Wallets logic with injected repo
      ledService(),                                  // Builtin LED logic
      cryptoService(),                               // Private keys, BTC address, encoding logic
      sdService(),                                   // SD Card logic
      usbService(),                                  // USB (keyboard) logic
      rfidService(),                                 // RFID tag read and write logic
      pinService(),                                  // PIN management
      encryptionService(),                            // Encryption/decryption
    
      // Selections with injected dependencies
      modeSelection(display, input),                 // Select the main mode
      filePathSelection(display, input, sdService), // Select a filepath from SD card (now with sdService)
      walletSelection(display, input),               // Select a wallet from a wallets list
      stringPromptSelection(display, input),         // Return the user typed string
      confirmationSelection(display, input),         // Return the user confirmation
      walletInformationSelection(display, input),    // Select a wallet infos (Name, Address, PubKey)
      mnemonicSelection(display, input),             // Select one word from the 24 mnemonic words
      mnemonicRestoreSelection(display, input),      // Return the user string for a mnemonic word
      keyboardLayoutSelection(display, input),       // Select a kb layout for USB string injection
      valueSelection(display, input),                // Select between QRCode and USB typing
      seedRestorationSelection(display, input),      // Select restoration method
    
      // Global manager to manage process as saveSD, readRFID...
      globalManager(display, input, cryptoService, walletService, sdService, rfidService, 
                    ledService, usbService, pinService, encryptionService, 
                    mnemonicSelection, mnemonicRestoreSelection,
                    stringPromptSelection, confirmationSelection, seedRestorationSelection, 
                    filePathSelection,keyboardLayoutSelection, walletSelection,
                    walletInformationSelection, valueSelection),

      // Specific managers for each controllers
      seedManager(globalManager),
      walletManager(globalManager),
      fileBrowserManager(globalManager),

      // Controllers with injected dependencies for routes handling
      modeController(display, input, modeSelection),
      walletController(walletManager),
      seedController(seedManager),
      fileBrowserController(fileBrowserManager) { }

void AppDispatcher::setup() {
    display.initialize();
    
    // 최초 실행 시 PIN 설정 확인
    if (!pinService.isPinSet()) {
        display.displayTopBar("Setup PIN");
        display.displaySubMessage("Set 6-digit PIN", 50, 2000);
        
        std::string pin1, pin2;
        bool pinMatch = false;
        
        while (!pinMatch) {
            pin1 = stringPromptSelection.select("Enter PIN", 0, false, true, true);
            if (pin1.empty()) {
                // PIN 설정 취소, 다시 시도
                display.displaySubMessage("Setup required", 50, 2000);
                continue;
            }
            
            pin2 = stringPromptSelection.select("Confirm PIN", 0, false, true, true);
            if (pin2.empty()) {
                display.displaySubMessage("Setup required", 50, 2000);
                continue;
            }
            
            if (pin1 == pin2) {
                if (pinService.setPin(pin1)) {
                    pinMatch = true;
                    display.displaySubMessage("PIN set!", 50, 2000);
                } else {
                    display.displaySubMessage("PIN must be 6 digits", 30, 2000);
                }
            } else {
                display.displaySubMessage("PINs don't match", 45, 2000);
            }
        }
    }
}

void AppDispatcher::run() {
    if (!selectionContext.getIsModeSelected()) {
        entropyContext.tick(); // this will generate entropy
        modeController.handleModeSelection();
        return;
    }

    switch (selectionContext.getCurrentSelectedMode()) {
        case SelectionModeEnum::PORTFOLIO:
            if (selectionContext.getIsWalletSelected()) {
                walletController.handleWalletInformationSelection();
            } else {
                walletController.handleWalletSelection();
            }
            break;

        case SelectionModeEnum::CREATE_WALLET:
            seedController.handleSeedGeneration();
            break;

        case SelectionModeEnum::LOAD_SD:
            fileBrowserController.handleFileSelection();
            break;

        case SelectionModeEnum::LOAD_SEED:
            seedController.handleSeedRestoration();
            break;

        case SelectionModeEnum::INFOS:
            seedController.handleSeedInformations();
            break;
    }
}

} // namespace dispatchers
