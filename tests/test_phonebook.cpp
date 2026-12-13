#include "filestorage.h"
#include "phonebook.h"
#include "validator.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
Contact makeContact(const std::string& first, const std::string& last, const std::string& date) {
    Contact c;
    c.setFirstName(first); c.setLastName(last); c.setBirthDate(date);
    c.setAddress("ул. Мира, д. 5, кв. \"2\"");
    c.setEmail(" abc123 @ mail.ru ");
    c.addPhone(PhoneNumber("8(812)123-45-67", PhoneType::Home));
    c.addPhone(PhoneNumber("+79121234567", PhoneType::Work));
    return c;
}
int main() {
    namespace fs = std::filesystem;
    const auto path = fs::current_path() / "phonebook_test_data.txt";
    fs::remove(path);
    try {
        for (const auto* p : {"+78121234567", "88121234567", "+7(812)1234567", "8(812)1234567", "+7(812)123-45-67", "8(812)123-45-67"}) {
            check(Validator::validatePhone(p), "phone format");
            check(Validator::normalizePhone(p) == "+78121234567", "phone normalization");
        }
        check(!Validator::validatePhone("+7(8121234567"), "bad phone");
        check(Validator::validateName("  Анна-Мария2  "), "Russian name");
        check(Validator::validateName("John Smith"), "Latin name");
        check(!Validator::validateName("1Анна") && !Validator::validateName("-Анна") && !Validator::validateName("Анна-"), "bad names");
        check(Validator::validateDate("29.02.2000") && !Validator::validateDate("29.02.1900") && !Validator::validateDate("31.04.2000") && !Validator::validateDate("01.01.9999"), "calendar");
        check(Validator::validateEmail(" abc123 @ mail.ru ") && !Validator::validateEmail("a b@mail.ru") && !Validator::validateEmail("a@@mail.ru"), "email");
        check(!Validator::validateAddress("a\nb"), "address control character");
        std::string error;
        PhoneBook book(std::make_unique<FileStorage>(path.string()));
        check(book.load(error), "load absent file");
        auto a = makeContact(" Анна ", "Иванова", "31.12.1999");
        auto b = makeContact("Борис", "Петров", "01.01.2000");
        auto invalid = a; invalid.setPhones({});
        check(!book.addContact(invalid,error), "required phone");
        check(book.addContact(a,error) && book.addContact(b,error), "add contacts");
        check(book.getContacts().size() == 2, "count");
        check(book.searchContacts({{Field::FirstName,"АННА"},{Field::Phone,"88121234567"}}).size() == 1, "multi-field search");
        auto sorted = book.getContacts();
        PhoneBook::sortContacts(sorted, Field::BirthDate, true);
        check(sorted.front().getId() == 1, "date sort");
        PhoneBook::sortContacts(sorted, Field::LastName, false);
        check(sorted.front().getId() == 2, "surname sort");
        PhoneBook reloaded(std::make_unique<FileStorage>(path.string()));
        check(reloaded.load(error), "load saved contacts");
        check(reloaded.findById(1)->getPhones().size() == 2, "phones persisted");
        check(reloaded.findById(1)->getAddress() == a.getAddress(), "quoted address round trip");
        check(reloaded.findById(1)->getEmail() == "abc123@mail.ru", "normalized email");
        auto edited = *reloaded.findById(1);
        edited.setFirstName("Мария");
        check(edited.editPhone(0, PhoneNumber("89120000000", PhoneType::Service)), "edit phone");
        check(edited.removePhone(1), "remove phone");
        check(reloaded.editContact(1,edited,error), "edit contact");
        check(reloaded.removeContact(2,error), "remove contact");
        check(book.load(error) && book.getContacts().size() == 1 && book.findById(1)->getFirstName() == "Мария", "reload edits");
        PhoneBook failing(std::make_unique<FileStorage>((path / "missing" / "data.txt").string()));
        check(!failing.addContact(a,error) && failing.getContacts().empty(), "rollback on save failure");
        { std::ofstream out(path); out << "bad file"; }
        check(!book.load(error) && book.getContacts().size() == 1, "corrupt file retains memory");
        fs::remove(path);
        std::cout << "All tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        fs::remove(path);
        std::cerr << e.what() << '\n';
        return 1;
    }
}
