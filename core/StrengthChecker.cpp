#include "StrengthChecker.h"
#include <cctype>
using namespace std;

static string toLowerCopy(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++) r[i] = tolower((unsigned char)r[i]);
    return r;
}

static bool isCommon(const string& pw) {
    const char* common[] = {"password", "123456", "12345678", "qwerty", "abc123",
                            "letmein", "admin", "welcome", "iloveyou", "111111"};
    string p = toLowerCopy(pw);
    for (int i = 0; i < 10; i++)
        if (p == common[i]) return true;
    return p.find("password") != string::npos;
}

// true if the same character appears 3 times in a row
static bool hasRepeats(const string& pw) {
    for (size_t i = 0; i + 2 < pw.size(); i++)
        if (pw[i] == pw[i + 1] && pw[i] == pw[i + 2]) return true;
    return false;
}

StrengthResult StrengthChecker::check(const string& pw) {
    StrengthResult r;
    r.score = 0;

    bool up = false, low = false, dig = false, sym = false;
    for (size_t i = 0; i < pw.size(); i++) {
        unsigned char c = pw[i];
        if (isupper(c)) up = true;
        else if (islower(c)) low = true;
        else if (isdigit(c)) dig = true;
        else sym = true;
    }

    // length points
    if (pw.size() >= 16) r.score += 3;
    else if (pw.size() >= 12) r.score += 2;
    else if (pw.size() >= 8) r.score += 1;
    if (pw.size() < 12) r.tips.push_back("Make it longer (12+ characters)");

    // variety points
    if (up) r.score++;  else r.tips.push_back("Add an uppercase letter");
    if (low) r.score++; else r.tips.push_back("Add a lowercase letter");
    if (dig) r.score++; else r.tips.push_back("Add a digit");
    if (sym) r.score++; else r.tips.push_back("Add a symbol like @ or #");

    // penalties
    if (isCommon(pw)) {
        r.score = 0;
        r.tips.push_back("This is a very common password. Avoid it");
    } else if (hasRepeats(pw)) {
        r.score--;
        r.tips.push_back("Avoid repeating a character 3 times in a row");
    }

    if (r.score < 0) r.score = 0;

    if (r.score <= 2) r.label = "Weak";
    else if (r.score <= 4) r.label = "Medium";
    else if (r.score <= 6) r.label = "Strong";
    else r.label = "Very Strong";

    return r;
}