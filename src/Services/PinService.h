#ifndef PIN_SERVICE_H
#define PIN_SERVICE_H

#include <string>
#include <vector>

namespace services {

class PinService {
public:
    PinService();
    
    // PIN 설정 (최초 실행 시)
    bool setPin(const std::string& pin);
    
    // PIN 검증
    bool verifyPin(const std::string& pin);
    
    // PIN 설정 여부 확인
    bool isPinSet();
    
    // PIN 삭제 (테스트용)
    bool clearPin();
    
    // 저장된 PIN 해시 가져오기
    std::string getPinHash();

private:
    std::string pinHash;
    std::string salt;
    
    // PIN 해시 생성 (PBKDF2-SHA256)
    std::string generatePinHash(const std::string& pin, const std::string& salt);
    
    // 랜덤 솔트 생성
    std::string generateSalt();
    
    // PIN 파일에서 로드
    void loadPinFromFile();
    
    // PIN을 파일에 저장
    void savePinToFile();
};

} // namespace services

#endif // PIN_SERVICE_H