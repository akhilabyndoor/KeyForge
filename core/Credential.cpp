#include "Credential.h"
#include <iostream>
#include <ctime>

using namespace std;

// gives today's date like 2026-12-15
static string todayDate() {
    time_t now = time(0);
    tm* t = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return string(buf);
}

Credential::Credential() {
    website = "";
    username = "";
    password = "";
    category = "Other";
    dateAdded = todayDate();
}

Credential::Credential(string web, string user, string pass, string cat) {
    website = web;
    username = user;
    password = pass;
    category = cat;
    dateAdded = todayDate();
}

Credential::Credential(string web, string user, string pass, string cat, string date) {
    website = web;
    username = user;
    password = pass;
    category = cat;
    dateAdded = date;
}

string Credential::getWebsite() const { return website; }
string Credential::getUsername() const { return username; }
string Credential::getPassword() const { return password; }
string Credential::getCategory() const { return category; }
string Credential::getDateAdded() const { return dateAdded; }

void Credential::setWebsite(string web) { website = web; }
void Credential::setUsername(string user) { username = user; }
void Credential::setPassword(string pass) { password = pass; }
void Credential::setCategory(string cat) { category = cat; }

void Credential::display() const {
    cout << "Website  : " << website << endl;
    cout << "Username : " << username << endl;
    cout << "Password : " << string(password.size(), '*') << endl;
    cout << "Category : " << category << endl;
    cout << "Added on : " << dateAdded << endl;
}

string Credential::toLine() const {
    return website + "|" + username + "|" + password + "|" + category + "|" + dateAdded;
}

bool operator==(const Credential& a, const Credential& b) {
    return a.getWebsite() == b.getWebsite() && a.getUsername() == b.getUsername();
}

ostream& operator<<(ostream& os, const Credential& c) {
    os << c.getWebsite() << " (" << c.getUsername() << ")";
    return os;
}