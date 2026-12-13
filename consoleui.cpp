#include "consoleui.h"
#include "validator.h"
#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>

namespace {
struct EndOfInput {};
std::string read(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string s;
    if (!std::getline(std::cin, s)) throw EndOfInput{};
    return Validator::trim(s);
}
int number(const std::string& prompt, int low, int high) {
    while (true) {
        std::istringstream input(read(prompt));
        int n;
        char extra;
        if (input >> n && !(input >> extra) && n >= low && n <= high) return n;
        std::cout << "Введите целое число в допустимом диапазоне.\n";
    }
}
std::string field(const std::string& title, const std::function<bool(const std::string&)>& valid,
                  bool required, const std::string* old = nullptr) {
    while (true) {
        std::string prompt = title;
        if (old) prompt += " [" + *old + "] (Enter — оставить" + std::string(required ? "" : ", - — очистить") + ")";
        else if (!required) prompt += " (Enter — пропустить)";
        auto s = read(prompt + ": ");
        if (old && s.empty()) return *old;
        if (!required && (s.empty() || (old && s == "-"))) return {};
        if (valid(s)) return s;
        std::cout << "Некорректное значение. Попробуйте ещё раз.\n";
    }
}
PhoneNumber inputPhone() {
    auto phone = field("Телефон (+7 или 8)", Validator::validatePhone, true);
    auto type = number("Тип (1 — рабочий, 2 — домашний, 3 — служебный): ", 1, 3);
    return PhoneNumber(Validator::normalizePhone(phone), static_cast<PhoneType>(type));
}
void showPhones(const Contact& c) {
    if (c.getPhones().empty()) std::cout << "Номеров пока нет.\n";
    for (std::size_t i = 0; i < c.getPhones().size(); ++i) {
        const auto& p = c.getPhones()[i];
        std::cout << i+1 << ". " << p.getNumber() << " (" << PhoneNumber::typeName(p.getType()) << ")\n";
    }
}
void editPhones(Contact& c) {
    while (true) {
        showPhones(c);
        auto choice = number("1 — добавить номер, 2 — изменить, 3 — удалить, 0 — готово: ", 0, 3);
        if (choice == 0) {
            if (!c.getPhones().empty()) return;
            std::cout << "Необходим хотя бы один телефон.\n";
        } else if (choice == 1) c.addPhone(inputPhone());
        else if (c.getPhones().empty()) std::cout << "Нет номеров для изменения.\n";
        else if (choice == 3 && c.getPhones().size() == 1) std::cout << "Нельзя удалить единственный телефон.\n";
        else {
            auto index = static_cast<std::size_t>(number("Порядковый номер телефона: ", 1, static_cast<int>(c.getPhones().size())) - 1);
            if (choice == 2) c.editPhone(index, inputPhone());
            else c.removePhone(index);
        }
    }
}
void fields(bool search) {
    std::cout << "1 — ID, 2 — фамилия, 3 — имя, 4 — отчество, 5 — адрес,\n"
                 "6 — дата рождения, 7 — email, 8 — телефон, 9 — тип телефона\n";
    if (search) std::cout << "10 — все поля, 0 — выполнить поиск\n";
}
void result(bool success, const std::string& error, const std::string& message) {
    std::cout << (success ? message : "Ошибка: " + error) << '\n';
}
}
ConsoleUI::ConsoleUI(PhoneBook& book) : book_(book) {}
void ConsoleUI::showMenu() const {
    std::cout << "\n=== Телефонный справочник ===\n"
                 "1. Показать все контакты\n2. Добавить контакт\n3. Изменить контакт\n"
                 "4. Удалить контакт\n5. Поиск\n6. Сортировка\n0. Выход\n";
}
Contact ConsoleUI::inputContact(const Contact* old) const {
    Contact c = old ? *old : Contact{};
    c.setFirstName(field("Имя", Validator::validateName, true, old ? &old->getFirstName() : nullptr));
    c.setLastName(field("Фамилия", Validator::validateName, true, old ? &old->getLastName() : nullptr));
    c.setMiddleName(field("Отчество", Validator::validateName, false, old ? &old->getMiddleName() : nullptr));
    c.setAddress(field("Адрес", Validator::validateAddress, false, old ? &old->getAddress() : nullptr));
    c.setBirthDate(field("Дата рождения (ДД.ММ.ГГГГ)", Validator::validateDate, false, old ? &old->getBirthDate() : nullptr));
    c.setEmail(Validator::normalizeEmail(field("Email", Validator::validateEmail, true, old ? &old->getEmail() : nullptr)));
    editPhones(c);
    return c;
}
void ConsoleUI::displayContacts(std::vector<Contact> contacts) const {
    PhoneBook::sortContacts(contacts, sortField_, ascending_);
    if (contacts.empty()) { std::cout << "Контакты не найдены.\n"; return; }
    for (const auto& c : contacts) {
        std::cout << "\nID: " << c.getId() << "\nФИО: " << c.getLastName() << ' ' << c.getFirstName()
                  << ' ' << c.getMiddleName() << "\nАдрес: " << c.getAddress()
                  << "\nДата рождения: " << c.getBirthDate() << "\nEmail: " << c.getEmail() << "\nТелефоны:\n";
        showPhones(c);
    }
    std::cout << "\nВсего: " << contacts.size() << '\n';
}
void ConsoleUI::add() {
    Contact c = inputContact();
    std::string error;
    bool ok = book_.addContact(std::move(c), error);
    result(ok, error, "Контакт добавлен и сохранён.");
}
void ConsoleUI::edit() {
    displayContacts(book_.getContacts());
    if (book_.getContacts().empty()) return;
    int id = number("ID контакта (0 — отмена): ", 0, std::numeric_limits<int>::max());
    if (id == 0) return;
    const auto* old = book_.findById(id);
    if (!old) { std::cout << "Контакт не найден.\n"; return; }
    Contact c = inputContact(old);
    std::string error;
    bool ok = book_.editContact(id, std::move(c), error);
    result(ok, error, "Контакт изменён и сохранён.");
}
void ConsoleUI::remove() {
    displayContacts(book_.getContacts());
    if (book_.getContacts().empty()) return;
    int id = number("ID контакта (0 — отмена): ", 0, std::numeric_limits<int>::max());
    if (id == 0) return;
    if (!book_.findById(id)) { std::cout << "Контакт не найден.\n"; return; }
    if (number("Удалить контакт? (1 — да, 0 — нет): ", 0, 1) == 0) return;
    std::string error;
    bool ok = book_.removeContact(id, error);
    result(ok, error, "Контакт удалён.");
}
void ConsoleUI::search() {
    std::vector<SearchCriterion> criteria;
    std::cout << "Добавьте одно или несколько условий. Контакт должен удовлетворять всем условиям.\n";
    while (true) {
        fields(true);
        int f = number("Поле: ", 0, 10);
        if (f == 0) break;
        auto query = read("Искомый текст (пусто — пропустить): ");
        if (!query.empty()) criteria.emplace_back(static_cast<Field>(f), query);
    }
    displayContacts(book_.searchContacts(criteria));
}
void ConsoleUI::sort() {
    fields(false);
    sortField_ = static_cast<Field>(number("Поле сортировки: ", 1, 9));
    ascending_ = number("1 — по возрастанию, 2 — по убыванию: ", 1, 2) == 1;
    displayContacts(book_.getContacts());
}
void ConsoleUI::run() {
    try {
        while (true) {
            showMenu();
            switch (number("Выберите действие: ", 0, 6)) {
            case 0: return;
            case 1: displayContacts(book_.getContacts()); break;
            case 2: add(); break;
            case 3: edit(); break;
            case 4: remove(); break;
            case 5: search(); break;
            case 6: sort(); break;
            }
        }
    } catch (const EndOfInput&) { std::cout << "\nВвод завершён.\n"; }
}
