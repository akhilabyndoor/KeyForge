#ifndef ENCRYPTOR_H
#define ENCRYPTOR_H

#include <string>

// abstract base class: cannot create a Cipher object directly
class Cipher {
public:
    virtual std::string encrypt(const std::string& text, const std::string& key) const = 0;
    virtual std::string decrypt(const std::string& text, const std::string& key) const = 0;
    virtual ~Cipher() {}
};

class XORCipher : public Cipher {
public:
    std::string encrypt(const std::string& text, const std::string& key) const;
    std::string decrypt(const std::string& text, const std::string& key) const;
};

class CaesarCipher : public Cipher {
public:
    std::string encrypt(const std::string& text, const std::string& key) const;
    std::string decrypt(const std::string& text, const std::string& key) const;
};

std::string toHex(const std::string& data);
std::string fromHex(const std::string& hex);

#endif