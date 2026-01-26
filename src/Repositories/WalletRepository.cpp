#include "WalletRepository.h"

namespace repositories {

bool WalletRepository::addWallet(const Wallet& wallet) {
    wallets.push_back(wallet);
    return true;
}

bool WalletRepository::updateWallet(const Wallet& updatedWallet) {
    for (auto& wallet : wallets) {
        if (wallet.getZPub() == updatedWallet.getZPub() && 
            wallet.getName() == updatedWallet.getName()) {
            wallet = updatedWallet;
            return true;
        }
    }
    return false; 
}

bool WalletRepository::deleteWallet(const std::string& walletName) {
    auto it = std::remove_if(wallets.begin(), wallets.end(), [&walletName](const Wallet& w) {
        return w.getName() == walletName;
    });

    if (it != wallets.end()) {
        wallets.erase(it, wallets.end()); 
        return true;
    }

    return false; // Wallet non trouvé
}

const std::vector<Wallet>& WalletRepository::getWallets() const {
    return wallets;
}

std::vector<std::string> WalletRepository::splitWallets(const std::string& fileContent) {
    std::vector<std::string> walletDataList;
    std::istringstream stream(fileContent);
    std::string line;
    std::string currentWalletData;
    auto maxWallets =  globalContext.getMaxAllowedWallet();

    while (std::getline(stream, line)) {
        // Detecter le début d'un wallet
        if (line.find("# WALLET") != std::string::npos) {
            currentWalletData.clear(); // Reset for new wallet

            // The 5 following lines are: Name, zPub, BitcoinAddress, Fingerprint, DerivePath
            for (int i = 0; i < 5; ++i) {
                if (std::getline(stream, line) && !line.empty()) {
                    currentWalletData += line + "\n";
                }
            }

            if (!currentWalletData.empty()) {
                walletDataList.push_back(currentWalletData);
                // Max allowed wallet count
                if (walletDataList.size() >= maxWallets) {
                    return walletDataList;
                }
            }
        }
    }
    return walletDataList;
}

Wallet WalletRepository::parseWallet(const std::string& walletData) {
    std::string name;
    std::string zPub;
    std::string xPub;
    std::string address;
    std::string fingerprint;
    std::string derivePath;

    std::istringstream stream(walletData);
    std::string line;

    while (std::getline(stream, line)) {
        auto delimiterPos = line.find(": ");
        if (delimiterPos == std::string::npos) continue;

        std::string key = line.substr(0, delimiterPos);
        std::string value = line.substr(delimiterPos + 2);

        // Clean bad chars
        key.erase(0, key.find_first_not_of(" \t\r\n"));
        key.erase(key.find_last_not_of(" \t\r\n") + 1);
        value.erase(0, value.find_first_not_of(" \t\r\n"));
        value.erase(value.find_last_not_of(" \t\r\n") + 1);

        if (key == "Name") {
            name = value;
        } else if (key == "zPub") {
            zPub = value;
        } else if (key == "BitcoinAddress") {
            address = value;
        } else if (key == "Fingerprint") {
            fingerprint = value;
        } else if (key == "DerivePath") {
            derivePath = value;
        }
    }

    return Wallet(name, zPub, address, "", fingerprint, derivePath);
}

void WalletRepository::loadAllWallets(const std::string& fileContent, const std::string& pin) {
    wallets.clear(); // delete existing wallets
    
    // 암호화된 파일인지 확인
    if (isFileEncrypted(fileContent)) {
        // PIN이 없으면 로드 불가
        if (pin.empty()) {
            return;
        }
        
        // 암호화된 데이터 추출 및 복호화
        std::string encryptedData = "";
        std::istringstream stream(fileContent);
        std::string line;
        
        while (std::getline(stream, line)) {
            if (line.find("Data: ") != std::string::npos) {
                encryptedData = line.substr(6); // "Data: " 제거
                break;
            }
        }
        
        // 복호화 시도
        std::string decryptedContent = encryptionService.decrypt(encryptedData, pin);
        if (decryptedContent.empty()) {
            return; // 복호화 실패 (PIN 틀림)
        }
        
        // 복호화된 내용으로 지갑 로드
        auto walletSegments = splitWallets(decryptedContent);
        for (const auto& walletData : walletSegments) {
            wallets.push_back(parseWallet(walletData));
        }
    } else {
        // 평문 파일 (기존 형식)
        auto walletSegments = splitWallets(fileContent);
        for (const auto& walletData : walletSegments) {
            wallets.push_back(parseWallet(walletData));
        }
    }
}

std::string WalletRepository::getWalletsFileContent(const std::string& pin) {
    // 평문 데이터 생성
    std::ostringstream plainContent;

    // Header
    plainContent << "Filetype: Card Wallet\n";
    plainContent << "Version: 2\n";
    plainContent << "\n";

    // Wallets
    for (size_t i = 0; i < wallets.size(); ++i) {
        const auto& wallet = wallets[i];

        std::string zPub = wallet.getZPub();
        std::string xPub = wallet.getXPub();
        std::string fingerprint = wallet.getFingerprint();
        std::string derivePath = wallet.getDerivePath();

        plainContent << "# WALLET " << (i + 1) << "\n";
        plainContent << "Name: " << wallet.getName().c_str() << "\n";
        plainContent << "zPub: " << zPub.c_str() << "\n";
        plainContent << "BitcoinAddress: " << wallet.getAddress().c_str() << "\n";
        plainContent << "Fingerprint: " << fingerprint.c_str() << "\n";
        plainContent << "DerivePath: " << derivePath.c_str() << "\n";
        plainContent << "\n";
    }

    std::string plainData = plainContent.str();
    
    // PIN이 제공되면 암호화
    if (!pin.empty()) {
        std::string encryptedData = encryptionService.encrypt(plainData, pin);
        if (!encryptedData.empty()) {
            std::ostringstream encryptedFile;
            encryptedFile << "Filetype: Card Wallet\n";
            encryptedFile << "Version: 3\n";
            encryptedFile << "Encrypted: true\n";
            encryptedFile << "Data: " << encryptedData << "\n";
            return encryptedFile.str();
        }
    }
    
    // PIN 없거나 암호화 실패 시 평문 반환
    return plainData;
}

bool WalletRepository::isFileEncrypted(const std::string& fileContent) {
    // 파일 형식 확인
    std::istringstream stream(fileContent);
    std::string line;
    bool isVersion3 = false;
    bool isEncrypted = false;
    
    while (std::getline(stream, line)) {
        if (line.find("Version: 3") != std::string::npos) {
            isVersion3 = true;
        }
        if (line.find("Encrypted: true") != std::string::npos) {
            isEncrypted = true;
        }
    }
    
    return isVersion3 && isEncrypted;
}

std::string WalletRepository::vectorToHexString(const std::vector<uint8_t>& vec) {
    std::ostringstream oss;
    for (uint8_t byte : vec) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    return oss.str();
}

std::vector<uint8_t> WalletRepository::hexStringToVector(const std::string& hex) {
    std::vector<uint8_t> vec;
    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byteString = hex.substr(i, 2);
        uint8_t byte = static_cast<uint8_t>(std::stoi(byteString, nullptr, 16));
        vec.push_back(byte);
    }
    return vec;
}

} // namespace repositories
