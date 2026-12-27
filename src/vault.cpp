#include "vault.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include <climits>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <vector>

namespace keyfish {
namespace {
// Fixed version and work factor. Changes require a new magic/version.
const unsigned char magic[] = {'K','E','Y','F','I','S','H',1};
const int saltLen = 16, nonceLen = 12, tagLen = 16, keyLen = 32;
const int iterations = 600000;
const size_t headerLen = sizeof(magic) + saltLen + nonceLen;
using Ctx = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;
struct Key {
    unsigned char bytes[keyLen] = {};
    ~Key() { OPENSSL_cleanse(bytes, sizeof(bytes)); }
};
void derive(Key &key, const std::string &password, const unsigned char *salt) {
    if (password.empty() || password.size() > INT_MAX)
        throw std::invalid_argument("Invalid vault password");
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt, saltLen,
                          iterations, EVP_sha256(), keyLen, key.bytes) != 1)
        throw std::runtime_error("Key derivation failed");
}
void checkSize(size_t n) {
    // Bound allocations and OpenSSL's int-sized length parameters.
    if (n > 16u * 1024u * 1024u) throw std::invalid_argument("Vault too large");
}
}
std::string sealVault(const std::string &plaintext, const std::string &password) {
    checkSize(plaintext.size());
    unsigned char salt[saltLen], nonce[nonceLen];
    if (RAND_bytes(salt, sizeof(salt)) != 1 || RAND_bytes(nonce, sizeof(nonce)) != 1)
        throw std::runtime_error("Random generation failed");
    Key key; derive(key, password, salt);
    std::string header(reinterpret_cast<const char *>(magic), sizeof(magic));
    header.append(reinterpret_cast<const char *>(salt), sizeof(salt));
    header.append(reinterpret_cast<const char *>(nonce), sizeof(nonce));
    Ctx ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx) throw std::runtime_error("Cipher allocation failed");
    std::vector<unsigned char> output(plaintext.size() + EVP_MAX_BLOCK_LENGTH);
    int n = 0, total = 0;
    if (EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1 ||
        EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, nonceLen, nullptr) != 1 ||
        EVP_EncryptInit_ex(ctx.get(), nullptr, nullptr, key.bytes, nonce) != 1 ||
        EVP_EncryptUpdate(ctx.get(), nullptr, &n, reinterpret_cast<const unsigned char *>(header.data()), static_cast<int>(header.size())) != 1 ||
        EVP_EncryptUpdate(ctx.get(), output.data(), &n, reinterpret_cast<const unsigned char *>(plaintext.data()), static_cast<int>(plaintext.size())) != 1)
        throw std::runtime_error("Vault encryption failed");
    total = n;
    if (EVP_EncryptFinal_ex(ctx.get(), output.data() + total, &n) != 1)
        throw std::runtime_error("Vault encryption failed");
    total += n;
    unsigned char tag[tagLen];
    if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, tagLen, tag) != 1)
        throw std::runtime_error("Vault encryption failed");
    header.append(reinterpret_cast<const char *>(output.data()), static_cast<size_t>(total));
    header.append(reinterpret_cast<const char *>(tag), sizeof(tag));
    return header;
}
std::string openVault(const std::string &envelope, const std::string &password) {
    if (envelope.size() < headerLen + tagLen || std::memcmp(envelope.data(), magic, sizeof(magic)) != 0)
        throw std::invalid_argument("Invalid vault format");
    size_t ciphertextLen = envelope.size() - headerLen - tagLen;
    checkSize(ciphertextLen);
    const auto *bytes = reinterpret_cast<const unsigned char *>(envelope.data());
    const unsigned char *salt = bytes + sizeof(magic), *nonce = salt + saltLen;
    Key key; derive(key, password, salt);
    Ctx ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx) throw std::runtime_error("Cipher allocation failed");
    std::vector<unsigned char> output(ciphertextLen + EVP_MAX_BLOCK_LENGTH);
    int n = 0, total = 0;
    if (EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1 ||
        EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, nonceLen, nullptr) != 1 ||
        EVP_DecryptInit_ex(ctx.get(), nullptr, nullptr, key.bytes, nonce) != 1 ||
        EVP_DecryptUpdate(ctx.get(), nullptr, &n, bytes, static_cast<int>(headerLen)) != 1 ||
        EVP_DecryptUpdate(ctx.get(), output.data(), &n, bytes + headerLen, static_cast<int>(ciphertextLen)) != 1)
        throw std::runtime_error("Vault decryption failed");
    total = n;
    // OpenSSL's API takes a mutable pointer, but does not modify the tag.
    unsigned char tag[tagLen];
    std::memcpy(tag, bytes + headerLen + ciphertextLen, tagLen);
    if (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, tagLen, tag) != 1 ||
        EVP_DecryptFinal_ex(ctx.get(), output.data() + total, &n) != 1) {
        OPENSSL_cleanse(output.data(), output.size());
        throw std::runtime_error("Wrong password or damaged vault");
    }
    total += n;
    std::string result(reinterpret_cast<const char *>(output.data()), static_cast<size_t>(total));
    OPENSSL_cleanse(output.data(), output.size());
    return result;
}
}
