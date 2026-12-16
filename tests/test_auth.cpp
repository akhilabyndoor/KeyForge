#include <iostream>
#include "MasterAuth.h"
using namespace std;

int main() {
    MasterAuth auth("test_master.dat");
    cout << "Set up before? " << auth.isSetUp() << endl;

    auth.setMasterPassword("MySecret#1");
    cout << "Correct password: " << auth.verify("MySecret#1") << endl;   // 1
    cout << "Wrong password  : " << auth.verify("mysecret#1") << endl;   // 0

    try { auth.setMasterPassword("abc"); }
    catch (const exception& e) { cout << "Caught: " << e.what() << endl; }
    return 0;
}