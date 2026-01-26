#ifndef ENCRYPTION_SERVICE_H
#define ENCRYPTION_SERVICE_H

#include <string>
#include <vector>

namespace services {

class EncryptionService {
public:
    EncryptionService();
    
    // 지갑 데이터 암호화
    std::string encrypt(const std::string& plainData, const std::string& pin);
    
    // 지갑 데이터 복호화
    std::string decrypt(const std::string& encryptedData, const std::string& pin);
    
private:
    // PIN에서 암호화 키 유도 (PBKDF2)
    std::string deriveKey(const std::string& pin, const std::string& salt);
    
    // Base64 인코딩
    std::string base64Encode(const std::string& input);
    
    // Base64 디코딩
    std::string base64Decode(const std::string& input);
    
    // 문자열을 바이트 배열로 변환
    std::vector<uint8_t> stringToBytes(const std::string& str);
    
    // 바이트 배열을 문자열로 변환
    std::string bytesToString(const std::vector<uint8_t>& bytes);
};

} // namespace services

#endif // ENCRYPTION_SERVICE_H