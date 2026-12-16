#include "FileManager.h"
#include "Encryptor.h"
#include "Exceptions.h"
#include <fstream>
#include <sstream>
#include <cctype>
using namespace std;

static const string HEADER = "KEYFORGE\n";

FileManager::FileManager(string file) {
    filename = file;
}

bool FileManager::exists() const {
    ifstream f(filename.c_str());
    return f.good();
}

static void copyFile(const string& from, const string& to) {
    ifstream in(from.c_str(), ios::binary);
    ofstream out(to.c_str(), ios::binary);
    if (in && out) out << in.rdbuf();
}

void FileManager::save(const vector<Credential>& list, const string& key) const {
    string plain = HEADER;
    for (size_t i = 0; i < list.size(); i++)
        plain += list[i].toLine() + "\n";

    XORCipher x;
    const Cipher& cipher = x;                      // use it through the base class
    string hex = toHex(cipher.encrypt(plain, key));

    if (exists()) copyFile(filename, filename + ".bak");   // backup of the old file

    ofstream out(filename.c_str());
    if (!out) throw FileException("Cannot open " + filename + " for writing");
    out << hex;
    if (!out) throw FileException("Error while writing " + filename);
}

vector<Credential> FileManager::load(const string& key) const {
    vector<Credential> list;
    if (!exists()) return list;                    // first run: empty vault

    ifstream in(filename.c_str());
    stringstream buffer;
    buffer << in.rdbuf();                          // read the whole file
    string hex = buffer.str();
    while (!hex.empty() && isspace((unsigned char)hex[hex.size() - 1]))
        hex.erase(hex.size() - 1);                 // trim trailing whitespace

    if (hex.empty()) throw FileException("Vault file is empty");

    string encrypted;
    try {
        encrypted = fromHex(hex);
    } catch (const invalid_argument&) {
        throw FileException("Vault file is corrupted");
    }

    XORCipher x;
    const Cipher& cipher = x;
    string plain = cipher.decrypt(encrypted, key);

    if (plain.compare(0, HEADER.size(), HEADER) != 0)
        throw AuthException("Wrong master password or corrupted vault");

    istringstream lines(plain.substr(HEADER.size()));
    string line;
    while (getline(lines, line)) {
        if (line.empty()) continue;
        vector<string> parts;
        stringstream ls(line);
        string part;
        while (getline(ls, part, '|')) parts.push_back(part);   // split by |
        if (parts.size() != 5) throw FileException("Vault file has a damaged entry");
        list.push_back(Credential(parts[0], parts[1], parts[2], parts[3], parts[4]));
    }
    return list;
}