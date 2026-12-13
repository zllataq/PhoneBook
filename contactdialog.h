#pragma once
#include "contact.h"
#include <QDialog>
#include <QString>

class QLineEdit;
class QDateEdit;
class QCheckBox;
class QTableWidget;

class ContactDialog : public QDialog {
public:
    explicit ContactDialog(const Contact& contact, QWidget* parent = nullptr);
    const Contact& contact() const;
protected:
    void accept() override;
private:
    void addPhoneRow(const PhoneNumber& phone = PhoneNumber{});
    Contact contact_;
    QLineEdit *first_, *last_, *middle_, *address_, *email_;
    QDateEdit* birth_;
    QCheckBox* hasBirth_;
    QTableWidget* phones_;
};
