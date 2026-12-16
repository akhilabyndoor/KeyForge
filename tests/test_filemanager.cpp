#include <iostream>
#include "FileManager.h"
#include "Exceptions.h"
using namespace std;

int main() {
    FileManager fm("test_vault.dat");

    vector<Credential> list;
    list.push_back(Credential("github.com", "rahul01", "Gh#Pass123", "Work"));
    list.push_back(Credential("mybank.com", "rahul", "B@nk2026!", "Banking"));
    fm.save(list, "master123");
    cout << "Saved " << list.size() << " entries." << endl;

    vector<Credential> back = fm.load("master123");
    cout << "Loaded " << back.size() << " entries:" << endl;
    for (size_t i = 0; i < back.size(); i++) cout << "  " << back[i].toLine() << endl;

    try {
        fm.load("wrongkey1");
        cout << "BUG: wrong key accepted" << endl;
    } catch (const AuthException& e) {
        cout << "Caught as expected: " << e.what() << endl;
    }
    return 0;
}