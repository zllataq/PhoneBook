#pragma once
#include <string>

enum class PhoneType { Work = 1, Home = 2, Service = 3 };

class PhoneNumber {
public:
    PhoneNumber(std::string number = {}, PhoneType type = PhoneType::Work);
    const std::string& getNumber() const;
    PhoneType getType() const;
    void setNumber(std::string number);
    void setType(PhoneType type);
    static std::string typeName(PhoneType type);
private:
    std::string number_;
    PhoneType type_;
};
