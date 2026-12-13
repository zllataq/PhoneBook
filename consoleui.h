#pragma once
#include "phonebook.h"

class ConsoleUI {
public:
    explicit ConsoleUI(PhoneBook& book);
    void run();
private:
    PhoneBook& book_;
    Field sortField_ = Field::Id;
    bool ascending_ = true;
    void showMenu() const;
    Contact inputContact(const Contact* previous = nullptr) const;
    void displayContacts(std::vector<Contact> contacts) const;
    void add();
    void edit();
    void remove();
    void search();
    void sort();
};
