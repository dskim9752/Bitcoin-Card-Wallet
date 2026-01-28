#ifndef WALLET_SERVICE_H
#define WALLET_SERVICE_H

#include <string>
#include <vector>
#include <Repositories/WalletRepository.h>
#include <Models/Wallet.h>
#include <Services/CryptoService.h>
#include <Contexts/GlobalContext.h>

using namespace models;
using namespace repositories;
using namespace contexts;

namespace services {

class WalletService {
private:
    WalletRepository& repository;  // Référence au repository
    std::vector<Wallet> wallets;   // Copie locale des wallets pour gestion en mémoire
    CryptoService& cryptoService;   // CryptoService pour l'encryption/decryption
    GlobalContext& globalContext;   // GlobalContext pour accéder au PIN

public:
    WalletService(WalletRepository& repository, CryptoService& cryptoService, GlobalContext& globalContext);

    bool addWallet(const Wallet& wallet);
    bool updateWallet(const Wallet& updatedWallet);
    bool deleteWallet(const std::string& walletName); 
    void clearAllWallets();
    Wallet getWallet(const std::string& walletName);
    std::vector<Wallet> getAllWallets();
    void loadAllWallets(const std::string& fileContent);
    std::string getWalletsFileContent();
    std::string publicKeyToHexString(const std::vector<uint8_t>& vec);
    
    // Encryption/Decryption methods
    std::string encryptWalletData(const std::string& walletData, const std::string& pin);
    std::string decryptWalletData(const std::string& encryptedData, const std::string& pin);
    bool isEncryptedContent(const std::string& content);
    
    // Individual wallet save/load methods
    std::string saveWalletToJson(const Wallet& wallet, const std::string& pin);
    Wallet loadWalletFromJson(const std::string& jsonContent, const std::string& pin);

private:
    // PKCS#7 padding helpers
    std::vector<uint8_t> addPKCS7Padding(const std::vector<uint8_t>& data, size_t blockSize);
    std::vector<uint8_t> removePKCS7Padding(const std::vector<uint8_t>& data);
};

} // namespace services

#endif // WALLET_SERVICE_H
