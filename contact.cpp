#include "contact.h"
#include <utility>
int Contact::getId() const { return id_; }
const std::string& Contact::getFirstName() const { return firstName_; }
const std::string& Contact::getLastName() const { return lastName_; }
const std::string& Contact::getMiddleName() const { return middleName_; }
const std::string& Contact::getAddress() const { return address_; }
const std::string& Contact::getBirthDate() const { return birthDate_; }
const std::string& Contact::getEmail() const { return email_; }
const std::vector<PhoneNumber>& Contact::getPhones() const { return phones_; }
void Contact::setId(int id) { id_ = id; }
void Contact::setFirstName(std::string v) { firstName_ = std::move(v); }
void Contact::setLastName(std::string v) { lastName_ = std::move(v); }
void Contact::setMiddleName(std::string v) { middleName_ = std::move(v); }
void Contact::setAddress(std::string v) { address_ = std::move(v); }
void Contact::setBirthDate(std::string v) { birthDate_ = std::move(v); }
void Contact::setEmail(std::string v) { email_ = std::move(v); }
void Contact::setPhones(std::vector<PhoneNumber> v) { phones_ = std::move(v); }
void Contact::addPhone(const PhoneNumber& phone) { phones_.push_back(phone); }
bool Contact::removePhone(std::size_t i) {
    if (i >= phones_.size()) return false;
    phones_.erase(phones_.begin() + static_cast<std::ptrdiff_t>(i));
    return true;
}
bool Contact::editPhone(std::size_t i, const PhoneNumber& p) {
    if (i >= phones_.size()) return false;
    phones_[i] = p;
    return true;
}
