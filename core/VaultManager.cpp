#include "VaultManager.h"
#include "Exceptions.h"
#include <stdexcept>
#include <cctype>
using namespace std;

VaultManager::VaultManager(string vaultFile) : fm(vaultFile) {
    unlocked = false;
}

// ---------- private helpers ----------
void VaultManager::requireUnlocked() const {
    if (!unlocked) throw AuthException("Vault is locked");
}

void VaultManager::checkIndex(int index) const {
    if (index < 0 || index >= (int)items.size())
        throw out_of_range("Invalid entry number");
}

static bool hasBadChar(const string& s) {
    return s.find('|') != string::npos || s.find('\n') != string::npos
        || s.find('\r') != string::npos;
}

void VaultManager::validate(const string& web, const string& user,
                            const string& pass, const string& cat) const {
    if (web.empty() || user.empty() || pass.empty())
        throw invalid_argument("Website, username and password cannot be empty");
    if (hasBadChar(web) || hasBadChar(user) || hasBadChar(pass) || hasBadChar(cat))
        throw invalid_argument("Fields cannot contain the '|' character or line breaks");
}

void VaultManager::save() {
    fm.save(items, key);
}

static string toLowerCopy(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = tolower((unsigned char)s[i]);
    return s;
}

// ---------- lock / unlock ----------
void VaultManager::unlock(const string& masterPassword) {
    items = fm.load(masterPassword);     // throws if the password is wrong
    key = masterPassword;
    unlocked = true;
}

void VaultManager::lock() {
    items.clear();
    key.clear();
    unlocked = false;
}

bool VaultManager::isUnlocked() const { return unlocked; }

// ---------- CRUD ----------
void VaultManager::add(const string& web, const string& user,
                       const string& pass, const string& cat) {
    requireUnlocked();
    string category = cat.empty() ? "Other" : cat;
    validate(web, user, pass, category);

    Credential entry(web, user, pass, category);
    for (size_t i = 0; i < items.size(); i++)
        if (items[i] == entry)           // our operator==
            throw invalid_argument("An entry for this website and username already exists");

    items.push_back(entry);
    save();
}

void VaultManager::update(int index, const string& web, const string& user,
                          const string& pass, const string& cat) {
    requireUnlocked();
    checkIndex(index);
    string category = cat.empty() ? "Other" : cat;
    validate(web, user, pass, category);

    items[index].setWebsite(web);
    items[index].setUsername(user);
    items[index].setPassword(pass);
    items[index].setCategory(category);
    save();
}

void VaultManager::remove(int index) {
    requireUnlocked();
    checkIndex(index);
    items.erase(items.begin() + index);
    save();
}

// case-insensitive partial match on website or username
vector<int> VaultManager::search(const string& text) const {
    requireUnlocked();
    vector<int> found;
    string q = toLowerCopy(text);
    for (size_t i = 0; i < items.size(); i++) {
        if (toLowerCopy(items[i].getWebsite()).find(q) != string::npos ||
            toLowerCopy(items[i].getUsername()).find(q) != string::npos)
            found.push_back((int)i);
    }
    return found;
}

const Credential& VaultManager::get(int index) const {
    requireUnlocked();
    checkIndex(index);
    return items[index];
}

int VaultManager::count() const { return (int)items.size(); }

// used when the master password changes: re-encrypts with the new key
void VaultManager::changeKey(const string& newKey) {
    requireUnlocked();
    key = newKey;
    save();
}