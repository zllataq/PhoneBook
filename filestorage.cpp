#include "filestorage.h"
#include "validator.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <unordered_set>
#include <utility>

FileStorage::FileStorage(std::string filePath) : filePath_(std::move(filePath)) {}

bool FileStorage::load(std::vector<Contact>& contacts, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const bool exists = fs::exists(filePath_, ec);
    if (ec) { error = "Не удалось проверить файл: " + ec.message(); return false; }
    if (!exists) { contacts.clear(); error.clear(); return true; }
    std::ifstream in(filePath_);
    if (!in) { error = "Не удалось открыть файл " + filePath_; return false; }
    std::string magic;
    int version;
    long long count;
    if (!(in >> magic >> version >> count) || magic != "PHONEBOOK" || version != 1 || count < 0) {
        error = "Неизвестный или повреждённый формат файла"; return false;
    }
    std::vector<Contact> result;
    std::unordered_set<int> ids;
    for (long long i = 0; i < count; ++i) {
        Contact c;
        int id;
        long long n;
        std::string first, last, middle, address, date, email;
        if (!(in >> id >> std::quoted(first) >> std::quoted(last) >> std::quoted(middle)
                 >> std::quoted(address) >> std::quoted(date) >> std::quoted(email) >> n)
            || id <= 0 || !ids.insert(id).second || n < 1) {
            error = "Повреждённая запись контакта"; return false;
        }
        c.setId(id); c.setFirstName(first); c.setLastName(last); c.setMiddleName(middle);
        c.setAddress(address); c.setBirthDate(date); c.setEmail(email);
        for (long long j = 0; j < n; ++j) {
            int type;
            std::string number;
            if (!(in >> type >> std::quoted(number)) || type < 1 || type > 3) {
                error = "Повреждённая запись телефона"; return false;
            }
            c.addPhone(PhoneNumber(number, static_cast<PhoneType>(type)));
        }
        if (!Validator::validateContact(c, error)) {
            error = "Ошибка в файле: " + error; return false;
        }
        result.push_back(std::move(c));
    }
    in >> std::ws;
    if (in.bad() || !in.eof()) { error = "Лишние данные или ошибка чтения"; return false; }
    contacts = std::move(result);
    error.clear();
    return true;
}

bool FileStorage::save(const std::vector<Contact>& contacts, std::string& error) {
    namespace fs = std::filesystem;
    // Сначала записываем временный файл, затем заменяем основной.
    const auto temp = filePath_ + ".tmp";
    std::ofstream out(temp, std::ios::trunc);
    if (!out) { error = "Не удалось открыть файл для записи"; return false; }
    out << "PHONEBOOK 1\n" << contacts.size() << '\n';
    for (const auto& c : contacts) {
        out << c.getId() << ' ' << std::quoted(c.getFirstName()) << ' '
            << std::quoted(c.getLastName()) << ' ' << std::quoted(c.getMiddleName()) << ' '
            << std::quoted(c.getAddress()) << ' ' << std::quoted(c.getBirthDate()) << ' '
            << std::quoted(c.getEmail()) << ' ' << c.getPhones().size() << '\n';
        for (const auto& p : c.getPhones())
            out << static_cast<int>(p.getType()) << ' ' << std::quoted(p.getNumber()) << '\n';
    }
    out.close();
    std::error_code ec;
    if (!out) { fs::remove(temp, ec); error = "Ошибка записи файла"; return false; }
    fs::rename(temp, filePath_, ec);
    if (ec) {
        error = "Не удалось заменить файл: " + ec.message();
        std::error_code ignored;
        fs::remove(temp, ignored);
        return false;
    }
    error.clear();
    return true;
}
