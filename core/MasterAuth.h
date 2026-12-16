#ifndef MASTERAUTH_H
#define MASTERAUTH_H

#include <string>

class MasterAuth {
private:
    std::string filename;

    static unsigned long long djb2(const std::string& s);
    static std::string makeSalt();
    static std::string hashWithSalt(const std::string& salt, const std::string& pw);

public:
    static const int MIN_LENGTH = 6;

    MasterAuth(std::string file);
    bool isSetUp() const;
    void setMasterPassword(const std::string& pw);
    bool verify(const std::string& pw) const;
};

#endif