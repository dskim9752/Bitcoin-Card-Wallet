#include "PinService.h"
#include <M5Cardputer.h>
#include <FS.h>
#include <SD.h>
#include <cstring>
#include <mbedtls/sha256.h>
#include <mbedtls/md5.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>

namespace services {

PinService::PinService() {
    loadPinFromFile();
}

bool PinService::setPin(const std::string& pin) {
    // PIN은 6자리여야 함
    if (pin.length() != 6) {
        return false;
    }
    
    // 모든 숫자인지 확인
    for (char c : pin) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    
    // 새로운 솔트 생성
    salt = generateSalt();
    
    // PIN 해시 생성
    pinHash = generatePinHash(pin, salt);
    
    // 파일에 저장
    savePinToFile();
    
    return true;
}

bool PinService::verifyPin(const std::string& pin) {
    if (pinHash.empty() || salt.empty()) {
        return false;
    }
    
    // 입력된 PIN으로 해시 생성
    std::string inputHash = generatePinHash(pin, salt);
    
    // 저장된 해시와 비교
    return (inputHash == pinHash);
}

bool PinService::isPinSet() {
    return !pinHash.empty() && !salt.empty();
}

bool PinService::clearPin() {
    pinHash.clear();
    salt.clear();
    
    // PIN 파일 삭제
    if (SD.exists("/.pin")) {
        SD.remove("/.pin");
    }
    
    return true;
}

std::string PinService::getPinHash() {
    return pinHash;
}

std::string PinService::generatePinHash(const std::string& pin, const std::string& salt) {
    // PBKDF2를 사용한 키 유도
    // 10000 반복, SHA-256 사용
    
    unsigned char hash[32];
    const unsigned char* saltBytes = (const unsigned char*)salt.c_str();
    const char* pinBytes = pin.c_str();
    
    // PBKDF2-HMAC-SHA256
    mbedtls_md_context_t md_ctx;
    const mbedtls_md_info_t* md_info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    
    mbedtls_md_init(&md_ctx);
    mbedtls_md_setup(&md_ctx, md_info, 1);
    
    // PIN을 키로 사용, 솔트와 함께 PBKDF2 수행
    int ret = mbedtls_pkcs5_pbkdf2_hmac(
        &md_ctx,
        (const unsigned char*)pinBytes, pin.length(),
        saltBytes, salt.length(),
        10000,  // 반복 횟수
        32,      // 출력 길이 (256-bit)
        hash
    );
    
    mbedtls_md_free(&md_ctx);
    
    if (ret != 0) {
        return "";
    }
    
    // 해시를 hex 문자열로 변환
    std::string hashHex = "";
    for (int i = 0; i < 32; i++) {
        char buf[3];
        sprintf(buf, "%02x", hash[i]);
        hashHex += buf;
    }
    
    return hashHex;
}

std::string PinService::generateSalt() {
    // 16바이트 랜덤 솔트 생성
    unsigned char saltBytes[16];
    
    // M5Cardputer의 난수 생성기 사용
    for (int i = 0; i < 16; i++) {
        saltBytes[i] = (unsigned char)(rand() % 256);
    }
    
    // 솔트를 hex 문자열로 변환
    std::string saltHex = "";
    for (int i = 0; i < 16; i++) {
        char buf[3];
        sprintf(buf, "%02x", saltBytes[i]);
        saltHex += buf;
    }
    
    return saltHex;
}

void PinService::loadPinFromFile() {
    // SD 카드에서 PIN 파일 로드
    if (!SD.exists("/.pin")) {
        return;
    }
    
    File pinFile = SD.open("/.pin", FILE_READ);
    if (!pinFile) {
        return;
    }
    
    // 파일 형식:
    // Filetype: Card Wallet
    // Version: 3
    // Type: PIN
    // PinHash: [hash]
    // Salt: [salt]
    
    String line;
    while (pinFile.available()) {
        line = pinFile.readStringUntil('\n');
        line.trim();
        
        if (line.startsWith("PinHash: ")) {
            pinHash = line.substring(9).c_str();
        } else if (line.startsWith("Salt: ")) {
            salt = line.substring(6).c_str();
        }
    }
    
    pinFile.close();
}

void PinService::savePinToFile() {
    // SD 카드에 PIN 파일 저장
    File pinFile = SD.open("/.pin", FILE_WRITE);
    if (!pinFile) {
        return;
    }
    
    pinFile.println("Filetype: Card Wallet");
    pinFile.println("Version: 3");
    pinFile.println("Type: PIN");
    pinFile.print("PinHash: ");
    pinFile.println(pinHash.c_str());
    pinFile.print("Salt: ");
    pinFile.println(salt.c_str());
    
    pinFile.close();
}

} // namespace services