#include "Encryptor.h"
#include <stdexcept>
using namespace std;

// ---------- XOR ----------
string XORCipher::encrypt(const string& text, const string& key) const {
    if (key.empty()) throw invalid_argument("Key cannot be empty");
    string out = text;
    for (size_t i = 0; i < text.size(); i++)
        out[i] = text[i] ^ key[i % key.size()];   // key repeats when it runs out
    return out;
}

string XORCipher::decrypt(const string& text, const string& key) const {
    return encrypt(text, key);   // XOR is its own reverse
}

// ---------- Caesar (byte version) ----------
// turns the key into a shift number by adding all its characters
static int shiftFromKey(const string& key) {
    if (key.empty()) throw invalid_argument("Key cannot be empty");
    int sum = 0;
    for (size_t i = 0; i < key.size(); i++) sum += (unsigned char)key[i];
    return sum % 256;
}

string CaesarCipher::encrypt(const string& text, const string& key) const {
    int shift = shiftFromKey(key);
    string out = text;
    for (size_t i = 0; i < text.size(); i++)
        out[i] = (char)(((unsigned char)text[i] + shift) % 256);
    return out;
}

string CaesarCipher::decrypt(const string& text, const string& key) const {
    int shift = shiftFromKey(key);
    string out = text;
    for (size_t i = 0; i < text.size(); i++)
        out[i] = (char)(((unsigned char)text[i] - shift + 256) % 256);
    return out;
}

// ---------- Hex helpers ----------
string toHex(const string& data) {
    const char* digits = "0123456789abcdef";
    string out;
    for (size_t i = 0; i < data.size(); i++) {
        unsigned char c = data[i];
        out += digits[c >> 4];     // upper 4 bits
        out += digits[c & 15];     // lower 4 bits
    }
    return out;
}

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    throw invalid_argument("Bad hex character");
}

string fromHex(const string& hex) {
    if (hex.size() % 2 != 0) throw invalid_argument("Hex length must be even");
    string out;
    for (size_t i = 0; i < hex.size(); i += 2) {
        int value = hexValue(hex[i]) * 16 + hexValue(hex[i + 1]);
        out += (char)value;
    }
    return out;
}