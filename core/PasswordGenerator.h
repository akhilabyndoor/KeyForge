#ifndef PASSWORDGENERATOR_H
#define PASSWORDGENERATOR_H

#include <string>

class PasswordGenerator {
public:
    static std::string generate(int length, bool useUpper, bool useDigits, bool useSymbols);
};

#endif