#include "phonebook.h"
#include "validator.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
std::string key(const Contact& c, Field f) {
    switch (f) {
    case Field::Id: return std::to_string(c.getId());
    case Field::FirstName: return c.getFirstName();
    case Field::LastName: return c.getLastName();
    case Field::MiddleName: return c.getMiddleName();
    case Field::Address: return c.getAddress();
    case Field::BirthDate: return c.getBirthDate();
    case Field::Email: return c.getEmail();
    case Field::Phone:
    case Field::PhoneType: {
        std::string s;
        for (const auto& p : c.getPhones()) {
            if (!s.empty()) s += ' ';
            s += f == Field::Phone ? p.getNumber() : PhoneNumber::typeName(p.getType());
        }
        return s;
    }
    case Field::All: {
        std::string s;
        for (int i = 1; i <= 9; ++i) s += key(c, static_cast<Field>(i)) + ' ';
        return s;
    }
    }
    return {};
}
std::string dateKey(const std::string& s) {
    if (s.empty()) return {};
    return s.substr(6,4) + s.substr(3,2) + s.substr(0,2);
}
bool matches(const Contact& c, Field f, const std::string& raw) {
    std::string query = Validator::trim(raw);
    if (f == Field::Phone || f == Field::All) {
        if (Validator::validatePhone(query)) query = Validator::normalizePhone(query);
    }
    return Validator::lower(key(c, f)).find(Validator::lower(query)) != std::string::npos;
}
}
PhoneBook::PhoneBook(std::unique_ptr<IStorage> storage) : storage_(std::move(storage)) {
    if (!storage_) throw std::invalid_argument("Storage is required");
}
bool PhoneBook::load(std::string& error) {
    std::vector<Contact> result;
    if (!storage_->load(result, error)) return false;
    contacts_ = std::move(result);
    return true;
}
bool PhoneBook::save(std::string& error) { return storage_->save(contacts_, error); }
bool PhoneBook::commit(std::vector<Contact> updated, std::string& error) {
    // Если сохранение не удалось, исходные данные в памяти не меняются.
    if (!storage_->save(updated, error)) return false;
    contacts_ = std::move(updated);
    return true;
}
const Contact* PhoneBook::findById(int id) const {
    const auto it = std::find_if(contacts_.begin(), contacts_.end(), [id](const Contact& c){ return c.getId() == id; });
    return it == contacts_.end() ? nullptr : &*it;
}
const std::vector<Contact>& PhoneBook::getContacts() const { return contacts_; }
bool PhoneBook::addContact(Contact c, std::string& error) {
    if (!Validator::validateContact(c, error)) return false;
    int maxId = 0;
    for (const auto& item : contacts_) maxId = std::max(maxId, item.getId());
    if (maxId == std::numeric_limits<int>::max()) { error = "Исчерпаны идентификаторы"; return false; }
    c.setId(maxId + 1);
    auto updated = contacts_;
    updated.push_back(std::move(c));
    return commit(std::move(updated), error);
}
bool PhoneBook::editContact(int id, Contact c, std::string& error) {
    if (!findById(id)) { error = "Контакт не найден"; return false; }
    if (!Validator::validateContact(c, error)) return false;
    c.setId(id);
    auto updated = contacts_;
    for (auto& item : updated) if (item.getId() == id) { item = std::move(c); break; }
    return commit(std::move(updated), error);
}
bool PhoneBook::removeContact(int id, std::string& error) {
    if (!findById(id)) { error = "Контакт не найден"; return false; }
    auto updated = contacts_;
    updated.erase(std::remove_if(updated.begin(), updated.end(), [id](const Contact& c){ return c.getId() == id; }), updated.end());
    return commit(std::move(updated), error);
}
std::vector<Contact> PhoneBook::searchContacts(const std::vector<SearchCriterion>& criteria) const {
    std::vector<Contact> result;
    for (const auto& c : contacts_) {
        if (std::all_of(criteria.begin(), criteria.end(), [&c](const SearchCriterion& criterion) {
            return matches(c, criterion.first, criterion.second);
        })) result.push_back(c);
    }
    return result;
}
void PhoneBook::sortContacts(std::vector<Contact>& contacts, Field field, bool ascending) {
    std::stable_sort(contacts.begin(), contacts.end(), [=](const Contact& a, const Contact& b) {
        if (field == Field::Id) return ascending ? a.getId() < b.getId() : a.getId() > b.getId();
        auto x = key(a, field), y = key(b, field);
        if (field == Field::BirthDate) { x = dateKey(x); y = dateKey(y); }
        else { x = Validator::lower(x); y = Validator::lower(y); }
        return ascending ? x < y : x > y;
    });
}
