#ifndef FILEPATH_SELECTION_H
#define FILEPATH_SELECTION_H

#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Contexts/GlobalContext.h>
#include <Enums/FileTypeEnum.h>
#include <Services/SdService.h>

using namespace views;
using namespace inputs;
using namespace contexts;
using namespace enums;
using namespace services;

namespace selections {

class FilePathSelection {
public:
    FilePathSelection(CardputerView& display, CardputerInput& input, SdService& sdService);
    std::string select(const std::vector<std::string>& elementNames, std::string folderName, 
                      std::string folderpath, uint16_t& selectionIndex, FileTypeEnum fileType);
private:
    CardputerView& display;
    CardputerInput& input;
    SdService& sdService;
    int16_t lastIndex;
    GlobalContext& globalContext = GlobalContext::getInstance();
    std::string toLowerCase(const std::string& input);
    void handleFirstRun(FileTypeEnum fileType);
    bool firstRun = true; // show infos about file only once
};

}

#endif // FILEPATH_SELECTION_H
