#include "contactdialog.h"
#include "validator.h"
#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QVariant>
#include <utility>

ContactDialog::ContactDialog(const Contact& contact, QWidget* parent)
    : QDialog(parent), contact_(contact) {
    setWindowTitle(contact.getId() ? "Редактирование контакта" : "Новый контакт");
    resize(560, 500);
    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    first_ = new QLineEdit(QString::fromStdString(contact.getFirstName()), this);
    last_ = new QLineEdit(QString::fromStdString(contact.getLastName()), this);
    middle_ = new QLineEdit(QString::fromStdString(contact.getMiddleName()), this);
    address_ = new QLineEdit(QString::fromStdString(contact.getAddress()), this);
    email_ = new QLineEdit(QString::fromStdString(contact.getEmail()), this);
    form->addRow("Имя *", first_);
    form->addRow("Фамилия *", last_);
    form->addRow("Отчество", middle_);
    form->addRow("Адрес", address_);
    hasBirth_ = new QCheckBox("Указать дату", this);
    birth_ = new QDateEdit(this);
    birth_->setCalendarPopup(true);
    birth_->setDisplayFormat("dd.MM.yyyy");
    birth_->setDateRange(QDate(1, 1, 1), QDate::currentDate().addDays(-1));
    const auto date = QDate::fromString(QString::fromStdString(contact.getBirthDate()), "dd.MM.yyyy");
    birth_->setDate(date.isValid() ? date : QDate::currentDate().addYears(-18));
    hasBirth_->setChecked(date.isValid());
    birth_->setEnabled(hasBirth_->isChecked());
    connect(hasBirth_, &QCheckBox::toggled, birth_, &QWidget::setEnabled);
    auto* birthLayout = new QHBoxLayout;
    birthLayout->addWidget(hasBirth_);
    birthLayout->addWidget(birth_);
    form->addRow("Дата рождения", birthLayout);
    form->addRow("Email *", email_);
    layout->addLayout(form);
    layout->addWidget(new QLabel("Телефоны * (минимум один)", this));
    phones_ = new QTableWidget(0, 2, this);
    phones_->setHorizontalHeaderLabels({"Номер", "Тип"});
    phones_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    phones_->setSelectionMode(QAbstractItemView::SingleSelection);
    phones_->setSelectionBehavior(QAbstractItemView::SelectRows);
    phones_->verticalHeader()->setVisible(false);
    for (const auto& phone : contact.getPhones()) addPhoneRow(phone);
    if (contact.getPhones().empty()) addPhoneRow();
    layout->addWidget(phones_, 1);
    auto* phoneActions = new QHBoxLayout;
    auto* add = new QPushButton("Добавить телефон", this);
    auto* remove = new QPushButton("Удалить телефон", this);
    phoneActions->addWidget(add);
    phoneActions->addWidget(remove);
    layout->addLayout(phoneActions);
    connect(add, &QPushButton::clicked, this, [this]{ addPhoneRow(); });
    connect(remove, &QPushButton::clicked, this, [this]{
        if (phones_->currentRow() >= 0) phones_->removeRow(phones_->currentRow());
    });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void ContactDialog::addPhoneRow(const PhoneNumber& phone) {
    const int row = phones_->rowCount();
    phones_->insertRow(row);
    auto* number = new QLineEdit(QString::fromStdString(phone.getNumber()), phones_);
    number->setPlaceholderText("+7(812)123-45-67");
    phones_->setCellWidget(row, 0, number);
    auto* type = new QComboBox(phones_);
    for (int i = 1; i <= 3; ++i)
        type->addItem(QString::fromStdString(PhoneNumber::typeName(static_cast<PhoneType>(i))), i);
    type->setCurrentIndex(type->findData(static_cast<int>(phone.getType())));
    phones_->setCellWidget(row, 1, type);
    phones_->setCurrentCell(row, 0);
}
const Contact& ContactDialog::contact() const { return contact_; }
void ContactDialog::accept() {
    Contact result = contact_;
    result.setFirstName(first_->text().toStdString());
    result.setLastName(last_->text().toStdString());
    result.setMiddleName(middle_->text().toStdString());
    result.setAddress(address_->text().toStdString());
    result.setEmail(email_->text().toStdString());
    result.setBirthDate(hasBirth_->isChecked() ? birth_->date().toString("dd.MM.yyyy").toStdString() : std::string{});
    result.setPhones({});
    for (int row = 0; row < phones_->rowCount(); ++row) {
        auto* number = static_cast<QLineEdit*>(phones_->cellWidget(row, 0));
        auto* type = static_cast<QComboBox*>(phones_->cellWidget(row, 1));
        result.addPhone(PhoneNumber(number->text().toStdString(), static_cast<PhoneType>(type->currentData().toInt())));
    }
    std::string error;
    if (!Validator::validateContact(result, error)) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(error));
        return;
    }
    contact_ = std::move(result);
    QDialog::accept();
}
