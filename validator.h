#pragma once
#include "contact.h"
#include <string>

class Validator {
public:
    static std::string trim(const std::string& value);
    static std::string normalizeEmail(const std::string& value);
    static std::string normalizePhone(const std::string& value);
    static std::string lower(const std::string& value);
    static bool validateName(const std::string& value);
    static bool validatePhone(const std::string& value);
    static bool validateEmail(const std::string& value);
    static bool validateDate(const std::string& value);
    static bool validateAddress(const std::string& value);
    // Проверяет все поля и нормализует их только при успешной проверке.
    static bool validateContact(Contact& contact, std::string& error);
};
