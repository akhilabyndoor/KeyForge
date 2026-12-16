#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cstdlib>
#ifdef _WIN32
#include <conio.h>
#endif
#include "VaultManager.h"
#include "MasterAuth.h"
#include "StrengthChecker.h"
#include "PasswordGenerator.h"
#include "Exceptions.h"
using namespace std;

// ================= input helpers =================
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {            // input closed (Ctrl+Z / Ctrl+D)
        cout << "\nInput closed. Bye." << endl;
        exit(0);
    }
    return s;
}

int readInt(const string& prompt) {
    string s = readLine(prompt);
    try { return stoi(s); }
    catch (...) { return -1; }         // not a number
}

bool askYesNo(const string& prompt) {
    string s = readLine(prompt);
    return !s.empty() && (s[0] == 'y' || s[0] == 'Y');
}

// shows * while typing (Windows). Other systems just read a normal line.
string readPassword(const string& prompt) {
    cout << prompt;
    string pw;
#ifdef _WIN32
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == 0 || (unsigned char)ch == 224) { _getch(); continue; }  // arrow keys
        if (ch == '\b') {
            if (!pw.empty()) { pw.erase(pw.size() - 1); cout << "\b \b"; }
        } else {
            pw += ch;
            cout << '*';
        }
    }
    cout << endl;
#else
    getline(cin, pw);
#endif
    return pw;
}

// ================= display helpers =================
void showStrength(const string& pw) {
    StrengthResult r = StrengthChecker::check(pw);
    cout << "Strength: " << r.label << " (" << r.score << "/7)" << endl;
    for (size_t i = 0; i < r.tips.size(); i++)
        cout << "  - " << r.tips[i] << endl;
}

vector<int> allIndexes(const VaultManager& v) {
    vector<int> all;
    for (int i = 0; i < v.count(); i++) all.push_back(i);
    return all;
}

void printTable(const VaultManager& vault, const vector<int>& idx) {
    if (idx.empty()) { cout << "No entries found." << endl; return; }
    cout << left << setw(5) << "No." << setw(26) << "Website" << setw(22) << "Username"
         << setw(12) << "Category" << "Added" << endl;
    cout << string(75, '-') << endl;
    for (size_t i = 0; i < idx.size(); i++) {
        const Credential& c = vault.get(idx[i]);
        cout << left << setw(5) << idx[i] + 1 << setw(26) << c.getWebsite()
             << setw(22) << c.getUsername() << setw(12) << c.getCategory()
             << c.getDateAdded() << endl;
    }
}

void revealPrompt(const VaultManager& vault) {
    if (vault.count() == 0) return;
    int n = readInt("Enter entry number to reveal its password (0 to skip): ");
    if (n == 0) return;
    const Credential& c = vault.get(n - 1);     // throws if number is invalid
    cout << c.getWebsite() << " / " << c.getUsername() << " -> " << c.getPassword() << endl;
}

// ================= menu actions =================
void addEntry(VaultManager& vault) {
    string web = readLine("Website: ");
    string user = readLine("Username: ");
    string pass = readPassword("Password (leave empty to generate one): ");
    if (pass.empty()) {
        pass = PasswordGenerator::generate(16, true, true, true);
        cout << "Generated password: " << pass << endl;
    }
    showStrength(pass);
    string cat = readLine("Category (Social/Banking/Work/Other): ");
    vault.add(web, user, pass, cat);
    cout << "Entry saved." << endl;
}

void viewAll(const VaultManager& vault) {
    printTable(vault, allIndexes(vault));
    revealPrompt(vault);
}

void searchEntries(const VaultManager& vault) {
    string q = readLine("Search for: ");
    printTable(vault, vault.search(q));
    revealPrompt(vault);
}

void updateEntry(VaultManager& vault) {
    printTable(vault, allIndexes(vault));
    int n = readInt("Entry number to update: ") - 1;
    Credential cur = vault.get(n);               // copy of the current values

    string web = readLine("Website [" + cur.getWebsite() + "] (Enter = keep): ");
    string user = readLine("Username [" + cur.getUsername() + "] (Enter = keep): ");
    string pass = readPassword("New password (Enter = keep): ");
    string cat = readLine("Category [" + cur.getCategory() + "] (Enter = keep): ");

    if (web.empty()) web = cur.getWebsite();
    if (user.empty()) user = cur.getUsername();
    if (cat.empty()) cat = cur.getCategory();
    if (pass.empty()) pass = cur.getPassword();
    else showStrength(pass);

    vault.update(n, web, user, pass, cat);
    cout << "Entry updated." << endl;
}

void deleteEntry(VaultManager& vault) {
    printTable(vault, allIndexes(vault));
    int n = readInt("Entry number to delete: ") - 1;
    Credential cur = vault.get(n);
    if (askYesNo("Delete " + cur.getWebsite() + " (" + cur.getUsername() + ")? (y/n): ")) {
        vault.remove(n);
        cout << "Entry deleted." << endl;
    } else {
        cout << "Cancelled." << endl;
    }
}

void generatorMenu() {
    int len = readInt("Length (4-64): ");
    bool up = askYesNo("Include uppercase? (y/n): ");
    bool dig = askYesNo("Include digits? (y/n): ");
    bool sym = askYesNo("Include symbols? (y/n): ");
    string pw = PasswordGenerator::generate(len, up, dig, sym);
    cout << "Generated: " << pw << endl;
    showStrength(pw);
}

void strengthMenu() {
    string pw = readPassword("Enter a password to check: ");
    showStrength(pw);
}

void changeMaster(VaultManager& vault, MasterAuth& auth) {
    string oldPw = readPassword("Current master password: ");
    if (!auth.verify(oldPw)) { cout << "Wrong password." << endl; return; }

    string n1 = readPassword("New master password: ");
    string n2 = readPassword("Confirm new master password: ");
    if (n1 != n2) { cout << "Passwords do not match." << endl; return; }
    if ((int)n1.size() < MasterAuth::MIN_LENGTH) {
        cout << "Must be at least " << to_string(MasterAuth::MIN_LENGTH) << " characters." << endl;
        return;
    }
    vault.changeKey(n1);            // re-encrypt the vault with the new key
    auth.setMasterPassword(n1);     // store the new hash
    cout << "Master password changed. Vault re-encrypted." << endl;
}

// ================= login =================
bool login(MasterAuth& auth, VaultManager& vault) {
    if (!auth.isSetUp()) {
        cout << "First run: create your master password." << endl;
        while (true) {
            string p1 = readPassword("Create master password (min 6 chars): ");
            string p2 = readPassword("Confirm master password: ");
            if (p1 != p2) { cout << "Passwords do not match. Try again." << endl; continue; }
            try {
                auth.setMasterPassword(p1);
                vault.unlock(p1);
                return true;
            } catch (const exception& e) {
                cout << "Error: " << e.what() << endl;
            }
        }
    }
    for (int attempt = 1; attempt <= 3; attempt++) {
        string pw = readPassword("Master password: ");
        if (auth.verify(pw)) {
            vault.unlock(pw);
            return true;
        }
        cout << "Wrong password. " << (3 - attempt) << " attempt(s) left." << endl;
    }
    return false;
}

void showMenu() {
    cout << "\n===== KeyForge =====" << endl;
    cout << "1. Add credential" << endl;
    cout << "2. View all" << endl;
    cout << "3. Search" << endl;
    cout << "4. Update" << endl;
    cout << "5. Delete" << endl;
    cout << "6. Generate password" << endl;
    cout << "7. Check password strength" << endl;
    cout << "8. Change master password" << endl;
    cout << "9. Exit" << endl;
}

// ================= main =================
int main() {
    MasterAuth auth("master.dat");
    VaultManager vault("vault.dat");

    cout << "=== KeyForge: Secure Password Manager ===" << endl;

    try {
        if (!login(auth, vault)) {
            cout << "Too many wrong attempts. Exiting." << endl;
            return 1;
        }
    } catch (const exception& e) {
        cout << "Error: " << e.what() << endl;
        return 1;
    }

    bool running = true;
    while (running) {
        showMenu();
        int choice = readInt("Choose: ");
        try {
            switch (choice) {
                case 1: addEntry(vault); break;
                case 2: viewAll(vault); break;
                case 3: searchEntries(vault); break;
                case 4: updateEntry(vault); break;
                case 5: deleteEntry(vault); break;
                case 6: generatorMenu(); break;
                case 7: strengthMenu(); break;
                case 8: changeMaster(vault, auth); break;
                case 9: running = false; break;
                default: cout << "Invalid choice." << endl;
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    }

    vault.lock();
    cout << "Vault locked. Goodbye!" << endl;
    return 0;
}