#include <iostream>
#include "Encryptor.h"
using namespace std;

int main() {
    string plain = "github.com|rahul01|MyPass#99";
    string key = "master123";

    XORCipher x;
    string hex = toHex(x.encrypt(plain, key));
    cout << "Hex       : " << hex << endl;
    cout << "Decrypted : " << x.decrypt(fromHex(hex), key) << endl;

    string wrong = x.decrypt(fromHex(hex), "wrongkey1");
    cout << "Wrong key : " << (wrong == plain ? "same (BUG)" : "different (good)") << endl;

    // polymorphism: same code works for both ciphers
    Cipher* ciphers[2] = { new XORCipher(), new CaesarCipher() };
    for (int i = 0; i < 2; i++) {
        string e = ciphers[i]->encrypt(plain, key);
        cout << "Cipher " << i << " round trip: "
             << (ciphers[i]->decrypt(e, key) == plain ? "OK" : "FAIL") << endl;
        delete ciphers[i];
    }
    return 0;
}