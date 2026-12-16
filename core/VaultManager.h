#ifndef VAULTMANAGER_H
#define VAULTMANAGER_H

#include <string>
#include <vector>
#include "Credential.h"
#include "FileManager.h"

class VaultManager {
private:
    std::vector<Credential> items;
    FileManager fm;
    std::string key;
    bool unlocked;

    void requireUnlocked() const;
    void checkIndex(int index) const;
    void validate(const std::string& web, const std::string& user,
                  const std::string& pass, const std::string& cat) const;
    void save();

public:
    VaultManager(std::string vaultFile);

    void unlock(const std::string& masterPassword);
    void lock();
    bool isUnlocked() const;

    void add(const std::string& web, const std::string& user,
             const std::string& pass, const std::string& cat);
    void update(int index, const std::string& web, const std::string& user,
                const std::string& pass, const std::string& cat);
    void remove(int index);

    std::vector<int> search(const std::string& text) const;
    const Credential& get(int index) const;
    int count() const;

    void changeKey(const std::string& newKey);
};

#endif