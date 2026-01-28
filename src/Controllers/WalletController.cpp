#include "WalletController.h"
#include <FS.h>

namespace controllers {

WalletController::WalletController(WalletManager& manager) : manager(manager) {}

void WalletController::handleWalletSelection() {
    // Clear existing wallets to reload from SD card
    manager.walletService.clearAllWallets();
    
    auto wallets = manager.walletService.getAllWallets();

    // No wallets currently in memory, try to load from /wallets directory
    if (wallets.empty()) {
        // Initialize SD card
        manager.display.displaySubMessage("Loading", 83);
        manager.sdService.begin();
        
        if (!manager.sdService.getSdState()) {
            manager.display.displaySubMessage("No SD card found", 30, 1500);
            
            auto confirmation = manager.confirmationSelection.select("No wallets found. Create new wallet?");
            if (confirmation) {
                selectionContext.setCurrentSelectedMode(SelectionModeEnum::CREATE_WALLET);
            } else {
                selectionContext.setIsModeSelected(false);
            }
            return;
        }
        
        // List all wallet files in /wallets directory
        std::vector<std::string> walletFiles;
        const char* walletDir = "/wallets";
        
        if (SD.exists(walletDir)) {
            File dir = SD.open(walletDir);
            File file = dir.openNextFile();
            
            while (file) {
                if (!file.isDirectory() && file.name()[0] != '.') {
                    std::string filename = file.name();
                    // Check if it's a .json file
                    if (filename.length() > 5 && filename.substr(filename.length() - 5) == ".json") {
                        walletFiles.push_back(filename);
                    }
                }
                file = dir.openNextFile();
            }
            dir.close();
        }
        
        // If no wallet files found
        if (walletFiles.empty()) {
            manager.display.displaySubMessage("No wallet files found", 30, 1500);
            manager.sdService.close();
            
            auto confirmation = manager.confirmationSelection.select("No wallets found. Create new wallet?");
            if (confirmation) {
                selectionContext.setCurrentSelectedMode(SelectionModeEnum::CREATE_WALLET);
            } else {
                selectionContext.setIsModeSelected(false);
            }
            return;
        }
        
        // Show wallet selection with wallet names only
        auto selectedFile = manager.walletSelection.selectFiles(walletFiles);
        
        // User canceled
        if (selectedFile.empty()) {
            selectionContext.setIsModeSelected(false);
            manager.sdService.close();
            return;
        }
        
        // Read the selected wallet file
        std::string fullPath = std::string(walletDir) + "/" + selectedFile;
        File file = SD.open(fullPath.c_str(), FILE_READ);
        
        if (!file) {
            manager.display.displaySubMessage("Failed to open file", 35, 2000);
            manager.sdService.close();
            return;
        }
        
        std::string fileContent = "";
        while (file.available()) {
            fileContent += (char)file.read();
        }
        file.close();
        
        // Check if file is encrypted
        bool needsPin = manager.walletService.isEncryptedContent(fileContent);
        
        Wallet loadedWallet;
        std::string pin;
        
        if (needsPin) {
            // Ask for PIN and decrypt
            bool pinValid = false;
            while (!pinValid) {
                pin = globalContext.getPin();
                
                // If PIN is already in memory, try it first
                if (!pin.empty()) {
                    loadedWallet = manager.walletService.loadWalletFromJson(fileContent, pin);
                    if (!loadedWallet.empty()) {
                        pinValid = true;
                        manager.display.displaySubMessage("Wallet loaded", 50, 1500);
                        break;
                    }
                }
                
                // Ask user for PIN
                manager.display.displayClearMainView();
                manager.display.displayTopBar("Enter PIN");
                delay(500);
                
                pin = manager.stringPromptSelection.select("Enter PIN:", 0, true, true);
                
                if (pin.empty()) {
                    selectionContext.setIsModeSelected(false);
                    manager.sdService.close();
                    return;
                }
                
                // Try to decrypt with PIN
                loadedWallet = manager.walletService.loadWalletFromJson(fileContent, pin);
                if (!loadedWallet.empty()) {
                    // Success - save PIN
                    globalContext.setPin(pin);
                    selectionContext.setIsPinEntered(true);
                    manager.display.displaySubMessage("Wallet loaded", 50, 1500);
                    pinValid = true;
                } else {
                    // Wrong PIN - ask to retry
                    auto retry = manager.confirmationSelection.select("Wrong PIN. Try again?");
                    if (!retry) {
                        selectionContext.setIsModeSelected(false);
                        manager.sdService.close();
                        return;
                    }
                }
            }
        } else {
            // File is not encrypted, load directly
            loadedWallet = manager.walletService.loadWalletFromJson(fileContent, "");
            if (loadedWallet.empty()) {
                manager.display.displaySubMessage("Failed to load wallet", 35, 2000);
                manager.sdService.close();
                return;
            }
            manager.display.displaySubMessage("Wallet loaded", 50, 1500);
        }
        
        // Add loaded wallet to repository
        manager.walletService.addWallet(loadedWallet);
        
        manager.sdService.close();
        
        // Directly go to the loaded wallet information page
        selectionContext.setCurrentSelectedWallet(loadedWallet);
        selectionContext.setIsWalletSelected(true);
        return;
    }

    // Now select from loaded wallets (for cases where wallets are already in memory)
    if (wallets.empty()) {
        auto confirmation = manager.confirmationSelection.select("No wallets found. Create new wallet?");
        if (confirmation) {
            selectionContext.setCurrentSelectedMode(SelectionModeEnum::CREATE_WALLET);
        } else {
            selectionContext.setIsModeSelected(false);
        }
        return;
    }

    // Select the desired wallet
    auto selectedWallet = manager.walletSelection.select(wallets);
    
    // User hits the return button if the returned wallet is empty
    if (selectedWallet.empty()) {
        selectionContext.setIsModeSelected(false); // Go back to menu
        return;
    }
    
    // Go to the next step
    selectionContext.setCurrentSelectedWallet(selectedWallet);
    selectionContext.setIsWalletSelected(true);
}

void WalletController::handleWalletInformationSelection() {
    // Get the selected wallet
    auto selectedWallet = selectionContext.getCurrentSelectedWallet();
    const uint8_t* selectedLayout = nullptr; // for keyboard layout

    // Select between Balance, Btc Address, PubKey, Sign
    auto selectedInfo = manager.walletInformationSelection.select(selectedWallet.getName());

    // Init usb keyboard
    switch (selectedInfo) {
        case WalletInformationEnum::BALANCE:
        case WalletInformationEnum::ADDRESS:
        case WalletInformationEnum::PUBLIC_KEY:
        case WalletInformationEnum::FINGERPRINT:
        case WalletInformationEnum::DERIVE_PATH:
            // Keyboard layout is not selected, this means usb keyboard is not init
            if (!selectionContext.getIsLayoutSelected()) {
                // Select keyboard layout and init it
                selectedLayout = manager.keyboardLayoutSelection.select();
                manager.usbService.setLayout(selectedLayout);
                manager.usbService.begin();
                selectionContext.setIsLayoutSelected(true);
            }
            break;
    }
    
    // Route to the selected wallet infos
    switch (selectedInfo) {
        case WalletInformationEnum::NONE: // when key return is hits
            selectionContext.setTransactionOngoing(false);
            selectionContext.setIsWalletSelected(false); // go back to wallet selection
            // Keep isSeedLoaded true to allow going back to sign transactions
            break;

        case WalletInformationEnum::BALANCE:
            manager.valueSelection.select(
                "Balance", 
                globalContext.getBitcoinBalanceUrl() + selectedWallet.getZPub(), 
                manager.usbService,
                manager.ledService
            );
            break;

        case WalletInformationEnum::ADDRESS:
            manager.valueSelection.select(
                "Address", 
                selectedWallet.getAddress(), 
                manager.usbService,
                manager.ledService
            );
            break;

        case WalletInformationEnum::SIGNATURE:
            selectionContext.setTransactionOngoing(true);
            // Check if seed is already loaded and mnemonic is available
            if (selectionContext.getIsSeedLoaded() && !selectedWallet.getMnemonic().empty()) {
                // Seed already loaded, go directly to PSBT file selection
                selectionContext.setCurrentSelectedMode(SelectionModeEnum::LOAD_SD);
                selectionContext.setCurrentSelectedFileType(FileTypeEnum::TRANSACTION);
            } else {
                // Seed not loaded, need to load seed
                selectionContext.setCurrentSelectedMode(SelectionModeEnum::LOAD_SEED);
            }            
            break;

        case WalletInformationEnum::PUBLIC_KEY:
            manager.valueSelection.select(
                "Public Zpub", 
                selectedWallet.getZPub(), 
                manager.usbService,
                manager.ledService
            );
            break;

        case WalletInformationEnum::FINGERPRINT:
            manager.valueSelection.select(
                "Fingerprint", 
                selectedWallet.getFingerprint(), 
                manager.usbService,
                manager.ledService
            );
            break;

        case WalletInformationEnum::DERIVE_PATH:
            manager.valueSelection.select(
                "Deriv Path", 
                selectedWallet.getDerivePath(), 
                manager.usbService,
                manager.ledService
            );
            break;
    }
}

} // namespace controllers