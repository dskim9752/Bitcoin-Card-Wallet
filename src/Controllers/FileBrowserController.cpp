#include "FileBrowserController.h"

namespace controllers {

FileBrowserController::FileBrowserController(FileBrowserManager& fileBrowserManager)
    : manager(fileBrowserManager) 
{}

void FileBrowserController::handleFileSelection() {
    std::vector<std::string> elementNames;
    std::string fileContent;
    auto selectedFileType = selectionContext.getCurrentSelectedFileType();

    // Check SD card
    manager.display.displaySubMessage("Loading", 83);
    manager.sdService.begin(); // SD card start
    if (!manager.sdService.getSdState()) {
        manager.display.displaySubMessage("SD card not found", 38, 2000);
        manager.sdService.close(); // SD card stop
        manager.selectionContext.setIsModeSelected(false);
        selectionContext.setTransactionOngoing(false);
        return;
    }

    // Get the file content if currentPath is a file or recursively go through folders
    do {
        // Check SD card state before accessing files
        if (!checkSdCardAvailable()) {
            manager.display.displaySubMessage("SD Card Removed", 40, 2000);
            manager.sdService.close();
            manager.selectionContext.setIsModeSelected(false);
            selectionContext.setTransactionOngoing(false);
            return;
        }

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

    selectionContext.setIsModeSelected(false); // go back to menu
    selectionContext.setIsWalletSelected(false);
    selectionContext.setCurrentSelectedFileType(FileTypeEnum::WALLET); // default
    selectionContext.setTransactionOngoing(false);
    
}

bool FileBrowserController::checkSdCardAvailable() {
    // Try to access root directory to verify SD card is actually present
    File test = SD.open("/");
    bool isCardPresent = test;
    if (test) {
        test.close();
    }
    
    // If card is not present but service thinks it is mounted, update state
    if (!isCardPresent && manager.sdService.getSdState()) {
        manager.sdService.close();
        return false;
    }
    
    return isCardPresent;
}

} // namespace controllers
