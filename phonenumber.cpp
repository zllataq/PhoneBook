#include "phonenumber.h"
#include <utility>
PhoneNumber::PhoneNumber(std::string number, PhoneType type)
    : number_(std::move(number)), type_(type) {}
const std::string& PhoneNumber::getNumber() const { return number_; }
PhoneType PhoneNumber::getType() const { return type_; }
void PhoneNumber::setNumber(std::string number) { number_ = std::move(number); }
void PhoneNumber::setType(PhoneType type) { type_ = type; }
std::string PhoneNumber::typeName(PhoneType type) {
    switch (type) {
    case PhoneType::Work: return "Рабочий";
    case PhoneType::Home: return "Домашний";
    case PhoneType::Service: return "Служебный";
    }
    return "Неизвестный";
}
