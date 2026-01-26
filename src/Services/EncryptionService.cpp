#include "EncryptionService.h"
#include <M5Cardputer.h>
#include <cstring>
#include <mbedtls/aes.h>
#include <mbedtls/gcm.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/base64.h>

namespace services {

EncryptionService::EncryptionService() {
    // 초기화
}

std::string EncryptionService::encrypt(const std::string& plainData, const std::string& pin) {
    // 1. 솔트 생성 (16바이트)
    unsigned char salt[16];
    for (int i = 0; i < 16; i++) {
        salt[i] = (unsigned char)(rand() % 256);
    }
    
    // 2. PIN에서 키 유도 (256비트)
    std::string key = deriveKey(pin, std::string((char*)salt, 16));
    if (key.length() != 32) {
        return "";
    }
    
    // 3. IV 생성 (12바이트)
    unsigned char iv[12];
    for (int i = 0; i < 12; i++) {
        iv[i] = (unsigned char)(rand() % 256);
    }
    
    // 4. AES-256-GCM 암호화
    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    
    const unsigned char* keyBytes = (const unsigned char*)key.c_str();
    const unsigned char* inputBytes = (const unsigned char*)plainData.c_str();
    size_t inputLen = plainData.length();
    
    // 출력 버퍼 (암호문 + 태그)
    unsigned char* output = new unsigned char[inputLen + 16];
    unsigned char tag[16];
    
    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, keyBytes, 256);
    if (ret != 0) {
        delete[] output;
        mbedtls_gcm_free(&gcm);
        return "";
    }
    
    // 암호화
    ret = mbedtls_gcm_crypt_and_tag(
        &gcm,
        MBEDTLS_GCM_ENCRYPT,
        inputLen,
        iv, 12,
        NULL, 0,
        inputBytes,
        output,
        16,  // 태그 길이
        tag
    );
    
    mbedtls_gcm_free(&gcm);
    
    if (ret != 0) {
        delete[] output;
        return "";
    }
    
    // 5. 결과 조합: salt + iv + ciphertext + tag
    std::vector<uint8_t> result;
    result.insert(result.end(), salt, salt + 16);
    result.insert(result.end(), iv, iv + 12);
    result.insert(result.end(), output, output + inputLen);
    result.insert(result.end(), tag, tag + 16);
    
    delete[] output;
    
    // 6. Base64 인코딩
    std::string resultStr(result.begin(), result.end());
    return base64Encode(resultStr);
}

std::string EncryptionService::decrypt(const std::string& encryptedData, const std::string& pin) {
    // 1. Base64 디코딩
    std::string decoded = base64Decode(encryptedData);
    if (decoded.length() < 16 + 12 + 16) { // salt + iv + tag 최소 길이
        return "";
    }
    
    // 2. 구조 파싱: salt(16) + iv(12) + ciphertext + tag(16)
    const unsigned char* data = (const unsigned char*)decoded.c_str();
    
    unsigned char salt[16];
    unsigned char iv[12];
    
    memcpy(salt, data, 16);
    memcpy(iv, data + 16, 12);
    
    size_t ciphertextLen = decoded.length() - 16 - 12 - 16;
    const unsigned char* ciphertext = data + 16 + 12;
    const unsigned char* tag = data + 16 + 12 + ciphertextLen;
    
    // 3. PIN에서 키 유도
    std::string key = deriveKey(pin, std::string((char*)salt, 16));
    if (key.length() != 32) {
        return "";
    }
    
    // 4. AES-256-GCM 복호화
    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    
    const unsigned char* keyBytes = (const unsigned char*)key.c_str();
    unsigned char* output = new unsigned char[ciphertextLen];
    
    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, keyBytes, 256);
    if (ret != 0) {
        delete[] output;
        mbedtls_gcm_free(&gcm);
        return "";
    }
    
    // 복호화 및 태그 검증
    ret = mbedtls_gcm_auth_decrypt(
        &gcm,
        ciphertextLen,
        iv, 12,
        NULL, 0,
        tag, 16,
        ciphertext,
        output
    );
    
    mbedtls_gcm_free(&gcm);
    
    if (ret != 0) {
        delete[] output;
        return "";  // 태그 불일치 또는 복호화 실패
    }
    
    // 5. 결과 반환
    std::string result((char*)output, ciphertextLen);
    delete[] output;
    
    return result;
}

std::string EncryptionService::deriveKey(const std::string& pin, const std::string& salt) {
    // PBKDF2-HMAC-SHA256로 키 유도
    unsigned char key[32];
    const unsigned char* saltBytes = (const unsigned char*)salt.c_str();
    const char* pinBytes = pin.c_str();
    
    mbedtls_md_context_t md_ctx;
    const mbedtls_md_info_t* md_info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    
    mbedtls_md_init(&md_ctx);
    mbedtls_md_setup(&md_ctx, md_info, 1);
    
    int ret = mbedtls_pkcs5_pbkdf2_hmac(
        &md_ctx,
        (const unsigned char*)pinBytes, pin.length(),
        saltBytes, salt.length(),
        10000,  // 반복 횟수
        32,      // 출력 길이 (256-bit)
        key
    );
    
    mbedtls_md_free(&md_ctx);
    
    if (ret != 0) {
        return "";
    }
    
    return std::string((char*)key, 32);
}

std::string EncryptionService::base64Encode(const std::string& input) {
    size_t outLen;
    const unsigned char* src = (const unsigned char*)input.c_str();
    
    // 출력 버퍼 크기 계산
    mbedtls_base64_encode(NULL, 0, &outLen, src, input.length());
    
    unsigned char* out = new unsigned char[outLen];
    mbedtls_base64_encode(out, outLen, &outLen, src, input.length());
    
    std::string result((char*)out, outLen);
    delete[] out;
    
    return result;
}

std::string EncryptionService::base64Decode(const std::string& input) {
    size_t outLen;
    const unsigned char* src = (const unsigned char*)input.c_str();
    
    // 출력 버퍼 크기 계산
    mbedtls_base64_decode(NULL, 0, &outLen, src, input.length());
    
    unsigned char* out = new unsigned char[outLen];
    mbedtls_base64_decode(out, outLen, &outLen, src, input.length());
    
    std::string result((char*)out, outLen);
    delete[] out;
    
    return result;
}

std::vector<uint8_t> EncryptionService::stringToBytes(const std::string& str) {
    return std::vector<uint8_t>(str.begin(), str.end());
}

std::string EncryptionService::bytesToString(const std::vector<uint8_t>& bytes) {
    return std::string(bytes.begin(), bytes.end());
}

} // namespace services