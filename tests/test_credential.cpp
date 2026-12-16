#include <iostream>
#include "Credential.h"
using namespace std;

int main() {
    Credential c("github.com", "rahul01", "secret~+removed@secret~+removed", "Work");

    cout << "--- display ---" << endl;
    c.display();

    cout << "\n--- getter ---" << endl;
    cout << "Real password: " << c.getPassword() << endl;

    c.setPassword("secret~+removed#secret~+removed");
    cout << "\n--- after setPassword ---" << endl;
    cout << c.toLine() << endl;

    Credential empty;
    cout << "\n--- empty one ---" << endl;
    empty.display();

    return 0;
}