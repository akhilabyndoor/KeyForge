#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>
#include "Credential.h"

class FileManager {
private:
    std::string filename;

public:
    FileManager(std::string file);
    bool exists() const;
    void save(const std::vector<Credential>& list, const std::string& key) const;
    std::vector<Credential> load(const std::string& key) const;
};

#endif