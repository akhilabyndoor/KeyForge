#ifndef STRENGTHCHECKER_H
#define STRENGTHCHECKER_H

#include <string>
#include <vector>

struct StrengthResult {
    int score;                          // 0 to 7
    std::string label;                  // Weak / Medium / Strong / Very Strong
    std::vector<std::string> tips;      // advice to improve
};

class StrengthChecker {
public:
    static StrengthResult check(const std::string& password);
};

#endif