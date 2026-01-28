#include "ModeController.h"

namespace controllers {

ModeController::ModeController(CardputerView& display, CardputerInput& input, ModeSelection& modeSelection)
    : display(display), input(input), modeSelection(modeSelection) {}

void ModeController::handleModeSelection() {
    // Clear seed loaded flag when entering main menu
    selectionContext.setIsSeedLoaded(false);
    
    SelectionModeEnum selectedMode = modeSelection.select();
    selectionContext.setCurrentSelectedMode(selectedMode);
    selectionContext.setIsModeSelected(true);
}

} // namespace controllers
