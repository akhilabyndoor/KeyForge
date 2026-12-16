#include "MasterAuth.h"
#include "Exceptions.h"
#include <fstream>
#include <random>
#include <stdexcept>
using namespace std;

MasterAuth::MasterAuth(string file) {
    filename = file;
}

bool MasterAuth::isSetUp() const {
    ifstream f(filename.c_str());
    return f.good();
}

// djb2: h = h * 33 + character, starting from 5381
unsigned long long MasterAuth::djb2(const string& s) {
    unsigned long long h = 5381;
    for (size_t i = 0; i < s.size(); i++)
        h = h * 33 + (unsigned char)s[i];
    return h;
}

string MasterAuth::makeSalt() {
    random_device rd;
    string digits = "0123456789abcdef";
    string salt;
    for (int i = 0; i < 8; i++) salt += digits[rd() % 16];
    return salt;
}

string MasterAuth::hashWithSalt(const string& salt, const string& pw) {
    string data = salt + pw;
    unsigned long long h = djb2(data);
    for (int i = 0; i < 1000; i++)               // repeat to slow down guessing
        h = djb2(to_string(h) + data);
    return to_string(h);
}

void MasterAuth::setMasterPassword(const string& pw) {
    if ((int)pw.size() < MIN_LENGTH)
        throw invalid_argument("Master password is too short");

    string salt = makeSalt();
    ofstream out(filename.c_str());
    if (!out) throw FileException("Cannot write " + filename);
    out << salt << ":" << hashWithSalt(salt, pw);
}

bool MasterAuth::verify(const string& pw) const {
    ifstream in(filename.c_str());
    if (!in) throw AuthException("Master password is not set up yet");

    string line;
    getline(in, line);
    size_t pos = line.find(':');
    if (pos == string::npos) throw FileException("Master file is corrupted");

    string salt = line.substr(0, pos);
    string stored = line.substr(pos + 1);
    return hashWithSalt(salt, pw) == stored;
}