#include "FileBrowserController.h"

namespace controllers {

FileBrowserController::FileBrowserController(FileBrowserManager& fileBrowserManager)
    : manager(fileBrowserManager) 
{}

void FileBrowserController::handleFileSelection() {
    std::vector<std::string> elementNames;
    std::string fileContent;
    auto selectedFileType = selectionContext.getCurrentSelectedFileType();

    // Check SD card - Retry loop for transaction in progress or seed loaded
    while (true) {
        manager.display.displaySubMessage("Loading", 83);
        manager.sdService.begin(); // SD card start
        
        if (manager.sdService.getSdState()) {
            break; // SD card found, proceed
        }
        
        manager.sdService.close(); // SD card stop
        
        // If transaction is ongoing or seed is loaded, offer retry
        if (selectionContext.getTransactionOngoing() || selectionContext.getIsSeedLoaded()) {
            manager.display.displaySubMessage("SD card not found", 38, 2000);
            auto retry = manager.confirmationSelection.select("Insert SD card and retry?");
            if (!retry) {
                // User canceled - go back to wallet info page, keep seed loaded
                selectionContext.setTransactionOngoing(false);
                selectionContext.setCurrentSelectedMode(SelectionModeEnum::PORTFOLIO);
                selectionContext.setIsWalletSelected(true);
                manager.sdService.close();
                return;
            }
            // Retry selected, continue loop
        } else {
            // No transaction in progress, go back to main menu
            manager.display.displaySubMessage("SD card not found", 38, 2000);
            manager.sdService.close();
            manager.selectionContext.setIsModeSelected(false);
            manager.selectionContext.setIsWalletSelected(false);
            return;
        }
    }

    // Get the file content if currentPath is a file or recursively go through folders
    do {
        // currentPath is a file
        if (manager.sdService.isFile(currentPath)) {
            // Load file with correct type
            if(manager.loadFile(currentPath, selectedFileType)) {
                manager.sdService.close(); // succesfully loaded, close sd
                currentPath = "/";
                return;
            }
           
            // Revert to parent dir, currentPath was not a valid file
            currentPath = manager.getParentDirectory(currentPath);
            currentPath = currentPath.empty() ? "/" : currentPath;
        }

        // Get currentPath folder elements from the cache if exist or get them from the sd card
        manager.display.displaySubMessage("Loading", 83);
        manager.removeCachedDirectoryElement(currentPath);
        elementNames = manager.getCachedDirectoryElements(currentPath); 
        
        // Select the file or folder
        uint16_t currentIndex = selectionContext.getCurrentFileIndex();
        currentPath = manager.filePathSelection.select(elementNames, manager.extractFilename(currentPath), 
                                                       currentPath, currentIndex, selectedFileType);

    } while (!currentPath.empty()); // user hits the return button at root path

    manager.sdService.close(); // SD card stop
    currentPath = "/"; // reset to root path

    // Handle cancel based on state
    if (selectionContext.getTransactionOngoing() || selectionContext.getIsSeedLoaded()) {
        // Transaction in progress or seed loaded - go back to wallet info page
        selectionContext.setCurrentSelectedMode(SelectionModeEnum::PORTFOLIO); // Go to portfolio mode
        selectionContext.setTransactionOngoing(false);
        selectionContext.setIsWalletSelected(true); // Keep wallet selected to show wallet info page
        // Keep isSeedLoaded true for wallet info page
    } else {
        // Normal file browsing - go back to menu
        selectionContext.setIsModeSelected(false);
        selectionContext.setIsWalletSelected(false);
        selectionContext.setCurrentSelectedFileType(FileTypeEnum::WALLET); // default
        selectionContext.setTransactionOngoing(false);
    }
    
}

} // namespace controllers
