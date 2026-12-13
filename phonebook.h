#pragma once
#include "istorage.h"
#include <memory>
#include <utility>
#include <vector>

enum class Field { Id = 1, LastName, FirstName, MiddleName, Address, BirthDate, Email, Phone, PhoneType, All };
using SearchCriterion = std::pair<Field, std::string>;

class PhoneBook {
public:
    explicit PhoneBook(std::unique_ptr<IStorage> storage);
    bool load(std::string& error);
    bool save(std::string& error);
    bool addContact(Contact contact, std::string& error);
    bool editContact(int id, Contact contact, std::string& error);
    bool removeContact(int id, std::string& error);
    const Contact* findById(int id) const;
    const std::vector<Contact>& getContacts() const;
    std::vector<Contact> searchContacts(const std::vector<SearchCriterion>& criteria) const;
    static void sortContacts(std::vector<Contact>& contacts, Field field, bool ascending = true);
private:
    std::vector<Contact> contacts_;
    std::unique_ptr<IStorage> storage_;
    bool commit(std::vector<Contact> updated, std::string& error);
};
