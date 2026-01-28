#include "WalletService.h"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace services {

WalletService::WalletService(WalletRepository& repository, CryptoService& cryptoService, GlobalContext& globalContext)
: repository(repository), cryptoService(cryptoService), globalContext(globalContext) {}

// PKCS#7 padding: add padding bytes equal to number of padding bytes needed
std::vector<uint8_t> WalletService::addPKCS7Padding(const std::vector<uint8_t>& data, size_t blockSize) {
    size_t paddingSize = blockSize - (data.size() % blockSize);
    std::vector<uint8_t> paddedData = data;
    paddedData.insert(paddedData.end(), paddingSize, static_cast<uint8_t>(paddingSize));
    return paddedData;
}

// Remove PKCS#7 padding
std::vector<uint8_t> WalletService::removePKCS7Padding(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return data;
    }
    
    uint8_t paddingSize = data.back();
    
    // Validate padding size
    if (paddingSize == 0 || paddingSize > data.size()) {
        return data; // Invalid padding, return original data
    }
    
    // Check all padding bytes match
    for (size_t i = data.size() - paddingSize; i < data.size(); i++) {
        if (data[i] != paddingSize) {
            return data; // Invalid padding, return original data
        }
    }
    
    // Remove padding
    return std::vector<uint8_t>(data.begin(), data.end() - paddingSize);
}

bool WalletService::addWallet(const Wallet& wallet) {
    if (repository.addWallet(wallet)) {
        return true;
    }
    return false;
}

void WalletService::clearAllWallets() {
    repository.clearAllWallets();
}

bool WalletService::updateWallet(const Wallet& updatedWallet) {
    return repository.updateWallet(updatedWallet);
}

bool WalletService::deleteWallet(const std::string& walletName) {
    return repository.deleteWallet(walletName);
}

Wallet WalletService::getWallet(const std::string& walletName) {
    for (const auto& wallet : repository.getWallets()) {
        if (wallet.getName() == walletName) {
            return wallet;
        }
    }
    return Wallet(); // Retourne un wallet vide si non trouvé
}

std::vector<Wallet> WalletService::getAllWallets() {
    return repository.getWallets();
}

void WalletService::loadAllWallets(const std::string& fileContent) {
    repository.loadAllWallets(fileContent);
}

std::string WalletService::getWalletsFileContent() {
    return repository.getWalletsFileContent();
}

std::string WalletService::publicKeyToHexString(const std::vector<uint8_t>& vec) {
    return repository.vectorToHexString(vec);
}

bool WalletService::isEncryptedContent(const std::string& content) {
    // Check if content starts with encryption marker
    return content.find("ENCRYPTED:") == 0;
}

std::string WalletService::encryptWalletData(const std::string& walletData, const std::string& pin) {
    // Check if content is too large
    if (walletData.length() > 8192) { // 8KB limit
        return "";
    }
    
    // Create a header to identify encrypted content
    std::string header = "ENCRYPTED:";
    
    // Convert wallet data to bytes
    std::vector<uint8_t> contentBytes(walletData.begin(), walletData.end());
    
    // Add PKCS#7 padding to make data multiple of 16 bytes
    contentBytes = addPKCS7Padding(contentBytes, 16);
    
    // Derive encryption key from PIN (use PIN as salt)
    // AES-128 requires 16-byte key
    std::vector<uint8_t> encryptionKey = cryptoService.deriveKeyFromPassphrase(pin, pin, 16);
    
    // Check if key derivation failed
    if (encryptionKey.empty()) {
        return "";
    }
    
    // Encrypt content with exception handling
    std::vector<uint8_t> encryptedBytes;
    try {
        encryptedBytes = cryptoService.encryptAES(contentBytes, encryptionKey);
    } catch (const std::exception& e) {
        // Handle encryption errors (e.g., invalid data size)
        return "";
    }
    
    // Check if encryption failed
    if (encryptedBytes.empty()) {
        return "";
    }
    
    // Convert encrypted bytes to hex string
    std::ostringstream hexStream;
    hexStream << header;
    for (uint8_t byte : encryptedBytes) {
        hexStream << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    
    return hexStream.str();
}

std::string WalletService::decryptWalletData(const std::string& encryptedData, const std::string& pin) {
    // Verify it's encrypted content
    if (!isEncryptedContent(encryptedData)) {
        return encryptedData; // Not encrypted content, return as is
    }
    
    // Extract the encrypted hex data (after "ENCRYPTED:")
    std::string hexData = encryptedData.substr(10);
    
    // Convert hex string to bytes
    std::vector<uint8_t> encryptedBytes;
    for (size_t i = 0; i < hexData.length(); i += 2) {
        std::string byteString = hexData.substr(i, 2);
        uint8_t byte = static_cast<uint8_t>(std::stoi(byteString, nullptr, 16));
        encryptedBytes.push_back(byte);
    }
    
    // Derive decryption key from PIN (use PIN as salt, same as encryption)
    // AES-128 requires 16-byte key
    std::vector<uint8_t> decryptionKey = cryptoService.deriveKeyFromPassphrase(pin, pin, 16);
    
    // Decrypt the content with exception handling
    std::vector<uint8_t> decryptedBytes;
    try {
        decryptedBytes = cryptoService.decryptAES(encryptedBytes, decryptionKey);
    } catch (const std::exception& e) {
        // Handle decryption errors (e.g., invalid data size, wrong key)
        return "";
    }
    
    // Remove PKCS#7 padding
    decryptedBytes = removePKCS7Padding(decryptedBytes);
    
    // Convert bytes back to string
    return std::string(decryptedBytes.begin(), decryptedBytes.end());
}

// Save wallet as individual JSON file
std::string WalletService::saveWalletToJson(const Wallet& wallet, const std::string& pin) {
    std::ostringstream json;
    
    // Get wallet data in text format
    json << "{\n";
    json << "  \"name\": \"" << wallet.getName() << "\",\n";
    json << "  \"zpub\": \"" << wallet.getZPub() << "\",\n";
    json << "  \"address\": \"" << wallet.getAddress() << "\",\n";
    json << "  \"fingerprint\": \"" << wallet.getFingerprint() << "\",\n";
    json << "  \"derivePath\": \"" << wallet.getDerivePath() << "\"\n";
    json << "}";
    
    std::string walletData = json.str();
    
    // Encrypt the data if PIN is provided
    if (!pin.empty()) {
        walletData = encryptWalletData(walletData, pin);
        if (walletData.empty()) {
            return "";
        }
    }
    
    return walletData;
}

// Load wallet from JSON file content
Wallet WalletService::loadWalletFromJson(const std::string& jsonContent, const std::string& pin) {
    // First try to decrypt if it's encrypted
    std::string decryptedContent = decryptWalletData(jsonContent, pin);
    
    if (decryptedContent.empty() && !isEncryptedContent(jsonContent)) {
        // Not encrypted and empty, return empty wallet
        return Wallet();
    }
    
    if (decryptedContent.empty()) {
        // Decryption failed (wrong PIN)
        return Wallet();
    }
    
    // Parse JSON content
    std::string name, zpub, address, fingerprint, derivePath;
    
    // Simple JSON parsing (assuming well-formed JSON)
    auto extractField = [&decryptedContent](const std::string& fieldName) -> std::string {
        std::string searchPattern = "\"" + fieldName + "\": \"";
        size_t pos = decryptedContent.find(searchPattern);
        if (pos != std::string::npos) {
            pos += searchPattern.length();
            size_t endPos = decryptedContent.find("\"", pos);
            if (endPos != std::string::npos) {
                return decryptedContent.substr(pos, endPos - pos);
            }
        }
        return "";
    };
    
    name = extractField("name");
    zpub = extractField("zpub");
    address = extractField("address");
    fingerprint = extractField("fingerprint");
    derivePath = extractField("derivePath");
    
    if (name.empty() || zpub.empty()) {
        return Wallet(); // Invalid wallet data
    }
    
    return Wallet(name, zpub, address, "", fingerprint, derivePath);
}

} // namespace services