#pragma once
#include "contact.h"
#include <string>
#include <vector>

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool load(std::vector<Contact>& contacts, std::string& error) = 0;
    virtual bool save(const std::vector<Contact>& contacts, std::string& error) = 0;
};
