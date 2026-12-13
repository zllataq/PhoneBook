#include "validator.h"
#include <algorithm>
#include <codecvt>
#include <ctime>
#include <locale>
#include <regex>
#include <tuple>
#include <utility>

namespace {
std::wstring wide(const std::string& s) {
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(s);
}
std::string utf8(const std::wstring& s) {
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(s);
}
bool space(wchar_t c) {
    return (c >= 9 && c <= 13) || c == 32 || c == 0x85 || c == 0xa0 ||
           c == 0x1680 || (c >= 0x2000 && c <= 0x200a) ||
           c == 0x2028 || c == 0x2029 || c == 0x202f || c == 0x205f || c == 0x3000;
}
}
std::string Validator::trim(const std::string& value) {
    try {
        const auto w = wide(value);
        auto a = std::find_if_not(w.begin(), w.end(), space);
        if (a == w.end()) return {};
        auto b = std::find_if_not(w.rbegin(), w.rend(), space).base();
        return utf8(std::wstring(a, b));
    } catch (const std::range_error&) { return value; }
}
std::string Validator::lower(const std::string& value) {
    try {
        auto w = wide(value);
        for (auto& c : w) {
            if ((c >= L'A' && c <= L'Z') || (c >= L'А' && c <= L'Я')) c += 32;
            else if (c == L'Ё') c = L'ё';
        }
        return utf8(w);
    } catch (const std::range_error&) { return value; }
}
bool Validator::validateName(const std::string& value) {
    // Поддержка русских и английских имён без зависимости от системной локали.
    static const std::wregex pattern(L"[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 -]*[A-Za-zА-Яа-яЁё0-9])?");
    try { return std::regex_match(wide(trim(value)), pattern); }
    catch (const std::range_error&) { return false; }
}
bool Validator::validatePhone(const std::string& value) {
    static const std::regex pattern(R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");
    return std::regex_match(trim(value), pattern);
}
std::string Validator::normalizePhone(const std::string& value) {
    if (!validatePhone(value)) return trim(value);
    const auto s = trim(value);
    std::string result = "+7";
    for (std::size_t i = s[0] == '+' ? 2 : 1; i < s.size(); ++i)
        if (s[i] >= '0' && s[i] <= '9') result += s[i];
    return result;
}
std::string Validator::normalizeEmail(const std::string& value) {
    const auto s = trim(value);
    const auto at = s.find('@');
    if (at == std::string::npos) return s;
    return trim(s.substr(0, at)) + "@" + trim(s.substr(at + 1));
}
bool Validator::validateEmail(const std::string& value) {
    static const std::regex pattern(R"([A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*)");
    return std::regex_match(normalizeEmail(value), pattern);
}
bool Validator::validateDate(const std::string& value) {
    static const std::regex pattern(R"(([0-9]{2})\.([0-9]{2})\.([0-9]{4}))");
    std::smatch m;
    const auto s = trim(value);
    if (!std::regex_match(s, m, pattern)) return false;
    const int d = std::stoi(m[1]), month = std::stoi(m[2]), y = std::stoi(m[3]);
    if (y < 1 || month < 1 || month > 12 || d < 1) return false;
    const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    const bool leap = y % 400 == 0 || (y % 4 == 0 && y % 100 != 0);
    if (d > days[month - 1] + (month == 2 && leap ? 1 : 0)) return false;
    const auto now = std::time(nullptr);
    const auto* today = std::localtime(&now);
    if (!today) return false;
    return std::make_tuple(y, month, d) <
           std::make_tuple(today->tm_year + 1900, today->tm_mon + 1, today->tm_mday);
}
bool Validator::validateAddress(const std::string& value) {
    // Адрес произвольный, кроме управляющих символов; поле необязательное.
    static const std::wregex pattern(L"[^\\x00-\\x1F\\x7F-\\x9F]*");
    try { return std::regex_match(wide(trim(value)), pattern); }
    catch (const std::range_error&) { return false; }
}
bool Validator::validateContact(Contact& c, std::string& error) {
    Contact v = c;
    v.setFirstName(trim(c.getFirstName()));
    v.setLastName(trim(c.getLastName()));
    v.setMiddleName(trim(c.getMiddleName()));
    v.setAddress(trim(c.getAddress()));
    v.setBirthDate(trim(c.getBirthDate()));
    v.setEmail(normalizeEmail(c.getEmail()));
    if (!validateName(v.getFirstName())) error = "Некорректное имя";
    else if (!validateName(v.getLastName())) error = "Некорректная фамилия";
    else if (!v.getMiddleName().empty() && !validateName(v.getMiddleName())) error = "Некорректное отчество";
    else if (!validateAddress(v.getAddress())) error = "Некорректный адрес";
    else if (!v.getBirthDate().empty() && !validateDate(v.getBirthDate())) error = "Некорректная дата рождения";
    else if (!validateEmail(v.getEmail())) error = "Некорректный email";
    else if (v.getPhones().empty()) error = "Нужен хотя бы один телефон";
    else {
        auto phones = v.getPhones();
        for (auto& p : phones) {
            if (!validatePhone(p.getNumber())) { error = "Некорректный телефон"; return false; }
            const int type = static_cast<int>(p.getType());
            if (type < 1 || type > 3) { error = "Некорректный тип телефона"; return false; }
            p.setNumber(normalizePhone(p.getNumber()));
        }
        v.setPhones(std::move(phones));
        c = std::move(v);
        error.clear();
        return true;
    }
    return false;
}
