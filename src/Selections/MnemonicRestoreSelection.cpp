#include "MnemonicRestoreSelection.h"

namespace selections {

MnemonicRestoreSelection::MnemonicRestoreSelection(CardputerView& display, CardputerInput& input)
    : display(display), input(input) {}

std::string MnemonicRestoreSelection::select(size_t index, size_t size, const std::string& currentWord) {
    std::string word = currentWord;  // 이미 입력된 단어로 초기화
    char key = KEY_NONE;
    size_t lastWordSize = word.size();  // 초기값 설정
    auto limit = 9;
    display.displayTopBar("Word " + std::to_string(index+1), false, false, false, 13);
    
    // 초기 화면 표시
    display.displayMnemonicWord(word, index, size, false, true);

    while (key != KEY_OK) {
        key = input.handler();

        // 화면 업데이트 (입력 변경 전)
        if (word.size() != lastWordSize) {
            display.displayMnemonicWord(word, index, size, false, true);
            lastWordSize = word.size();
        }

        // 방향키 처리 (입력 처리 전에 먼저 확인)
        if (key == KEY_ARROW_RIGHT) {
            // 오른쪽 화살표도 저장 후 다음 단어로 이동
            if (word.size() >= 4) {
                for (int i = 0; i < 2048; i++) {
                    if (word.substr(0, 4) == std::string(wordlist[i]).substr(0, 4)) {
                        return std::string(wordlist[i]);  // 완전한 단어 반환
                    }
                }
            }
            return word;  // 4글자 미만이면 그대로 반환
        }
        if (key == KEY_RETURN_CUSTOM) {
            // 첫 번째 단어(0)일 때만 취소, 그 외에는 이전 단어로 이동
            if (index == 0) {
                return "[CANCEL]";  // 취소
            } else {
                return "[PREV]";  // 이전 단어로 이동
            }
        }

        // 입력 처리
        if (isalnum(key) && word.size() < limit) {
            word += key;
        }

        if (key == KEY_DEL) {
            if (!word.empty()) {
                word.pop_back();
            }
        }
    }

   if (word.size() >= 4) {
        for (int i = 0; i < 2048; i++) {
            // substr을 사용한 방법
            if (word.substr(0, 4) == std::string(wordlist[i]).substr(0, 4)) {
                return std::string(wordlist[i]);  // 완전한 단어 반환
            }
        }
    }
    
    return word;
}

} // namespace selections
