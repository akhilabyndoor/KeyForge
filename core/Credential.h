#ifndef CREDENTIAL_H
#define CREDENTIAL_H

#include <string>
#include <iostream>

class Credential {
private:
    std::string website;
    std::string username;
    std::string password;
    std::string category;
    std::string dateAdded;

public:
    Credential();
    Credential(std::string web, std::string user, std::string pass, std::string cat);
    Credential(std::string web, std::string user, std::string pass,
               std::string cat, std::string date);

    std::string getWebsite() const;
    std::string getUsername() const;
    std::string getPassword() const;
    std::string getCategory() const;
    std::string getDateAdded() const;

    void setWebsite(std::string web);
    void setUsername(std::string user);
    void setPassword(std::string pass);
    void setCategory(std::string cat);

    void display() const;
    std::string toLine() const;
};

bool operator==(const Credential& a, const Credential& b);
std::ostream& operator<<(std::ostream& os, const Credential& c);

#endif