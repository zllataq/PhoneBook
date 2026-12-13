#pragma once
#include "phonenumber.h"
#include <string>
#include <vector>
#include <cstddef>

class Contact {
public:
    int getId() const;
    const std::string& getFirstName() const;
    const std::string& getLastName() const;
    const std::string& getMiddleName() const;
    const std::string& getAddress() const;
    const std::string& getBirthDate() const;
    const std::string& getEmail() const;
    const std::vector<PhoneNumber>& getPhones() const;
    void setId(int id);
    void setFirstName(std::string value);
    void setLastName(std::string value);
    void setMiddleName(std::string value);
    void setAddress(std::string value);
    void setBirthDate(std::string value);
    void setEmail(std::string value);
    void setPhones(std::vector<PhoneNumber> value);
    void addPhone(const PhoneNumber& phone);
    bool removePhone(std::size_t index);
    bool editPhone(std::size_t index, const PhoneNumber& phone);
private:
    int id_ = 0;
    std::string firstName_, lastName_, middleName_, address_, birthDate_, email_;
    std::vector<PhoneNumber> phones_;
};
