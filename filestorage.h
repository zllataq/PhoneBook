#pragma once
#include "istorage.h"

class FileStorage : public IStorage {
public:
    explicit FileStorage(std::string filePath);
    bool load(std::vector<Contact>& contacts, std::string& error) override;
    bool save(const std::vector<Contact>& contacts, std::string& error) override;
private:
    std::string filePath_;
};
