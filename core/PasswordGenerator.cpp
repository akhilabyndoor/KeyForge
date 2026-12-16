#include "PasswordGenerator.h"
#include <random>
#include <algorithm>
#include <stdexcept>
using namespace std;

// one random engine for the whole program, seeded once from the OS
static mt19937& engine() {
    static mt19937 gen(random_device{}());
    return gen;
}

// pick one random character from a set
static char pick(const string& set) {
    uniform_int_distribution<int> dist(0, (int)set.size() - 1);
    return set[dist(engine())];
}

string PasswordGenerator::generate(int length, bool useUpper, bool useDigits, bool useSymbols) {
    if (length < 4 || length > 64)
        throw invalid_argument("Length must be between 4 and 64");

    string lowerSet = "abcdefghijklmnopqrstuvwxyz";
    string upperSet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    string digitSet = "0123456789";
    string symbolSet = "!@#$%^&*()-_=+?";   // no '|' because it is our file separator

    string pool = lowerSet;
    string result;
    result += pick(lowerSet);                      // guarantee one of each chosen type
    if (useUpper)   { pool += upperSet;  result += pick(upperSet); }
    if (useDigits)  { pool += digitSet;  result += pick(digitSet); }
    if (useSymbols) { pool += symbolSet; result += pick(symbolSet); }

    while ((int)result.size() < length)
        result += pick(pool);

    shuffle(result.begin(), result.end(), engine());
    return result;
}