#include "mainwindow.h"
#include "contactdialog.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QVariant>

namespace {
const QStringList headers = {"ID", "Фамилия", "Имя", "Отчество", "Адрес",
                             "Дата рождения", "Email", "Телефоны", "Типы телефонов"};
void fillFields(QComboBox* combo) {
    combo->addItem("Все поля", static_cast<int>(Field::All));
    for (int i = 0; i < headers.size(); ++i) combo->addItem(headers[i], i + 1);
}
}

MainWindow::MainWindow(PhoneBook& book, const QString& storageName, QWidget* parent)
    : QMainWindow(parent), book_(book) {
    setWindowTitle("PhoneBook — Телефонный справочник");
    resize(1100, 620);
    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(new QLabel("Хранилище: " + storageName, central));

    // Два независимых условия поиска объединяются логическим И.
    field1_ = new QComboBox(central);
    field2_ = new QComboBox(central);
    fillFields(field1_);
    fillFields(field2_);
    field2_->setCurrentIndex(7); // Email
    query1_ = new QLineEdit(central);
    query2_ = new QLineEdit(central);
    query1_->setPlaceholderText("Первое условие поиска");
    query2_->setPlaceholderText("Второе условие (необязательно)");
    auto* filters = new QHBoxLayout;
    filters->addWidget(field1_);
    filters->addWidget(query1_, 1);
    filters->addWidget(field2_);
    filters->addWidget(query2_, 1);
    auto* reset = new QPushButton("Сбросить", central);
    filters->addWidget(reset);
    layout->addLayout(filters);

    auto* actions = new QHBoxLayout;
    auto* addButton = new QPushButton("Добавить", central);
    editButton_ = new QPushButton("Изменить", central);
    removeButton_ = new QPushButton("Удалить", central);
    actions->addWidget(addButton);
    actions->addWidget(editButton_);
    actions->addWidget(removeButton_);
    actions->addStretch();
    layout->addLayout(actions);

    table_ = new QTableWidget(central);
    table_->setColumnCount(headers.size());
    table_->setHorizontalHeaderLabels(headers);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    table_->verticalHeader()->setVisible(false);
    auto* header = table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(true);
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(sortColumn_, sortOrder_);
    layout->addWidget(table_, 1);
    count_ = new QLabel(this);
    statusBar()->addPermanentWidget(count_);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addContact);
    connect(editButton_, &QPushButton::clicked, this, &MainWindow::editContact);
    connect(removeButton_, &QPushButton::clicked, this, &MainWindow::removeContact);
    connect(table_, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateActions);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int){ editContact(); });
    connect(query1_, &QLineEdit::textChanged, this, [this]{ refreshTable(); });
    connect(query2_, &QLineEdit::textChanged, this, [this]{ refreshTable(); });
    connect(field1_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]{ refreshTable(); });
    connect(field2_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]{ refreshTable(); });
    connect(reset, &QPushButton::clicked, this, [this]{ query1_->clear(); query2_->clear(); });
    connect(header, &QHeaderView::sectionClicked, this, [this, header](int column){
        sortOrder_ = column == sortColumn_ && sortOrder_ == Qt::AscendingOrder
            ? Qt::DescendingOrder : Qt::AscendingOrder;
        sortColumn_ = column;
        header->setSortIndicator(sortColumn_, sortOrder_);
        refreshTable();
    });
    refreshTable();
    table_->resizeColumnsToContents();
}

void MainWindow::refreshTable() {
    const int previous = selectedId();
    std::vector<SearchCriterion> criteria;
    if (!query1_->text().trimmed().isEmpty())
        criteria.emplace_back(static_cast<Field>(field1_->currentData().toInt()), query1_->text().toStdString());
    if (!query2_->text().trimmed().isEmpty())
        criteria.emplace_back(static_cast<Field>(field2_->currentData().toInt()), query2_->text().toStdString());
    auto contacts = book_.searchContacts(criteria);
    PhoneBook::sortContacts(contacts, static_cast<Field>(sortColumn_ + 1), sortOrder_ == Qt::AscendingOrder);
    table_->clearContents();
    table_->setRowCount(static_cast<int>(contacts.size()));
    int selected = -1;
    for (int row = 0; row < table_->rowCount(); ++row) {
        const auto& c = contacts[static_cast<std::size_t>(row)];
        QStringList numbers, types;
        for (const auto& p : c.getPhones()) {
            numbers << QString::fromStdString(p.getNumber());
            types << QString::fromStdString(PhoneNumber::typeName(p.getType()));
        }
        const QStringList values = {QString::number(c.getId()), QString::fromStdString(c.getLastName()),
            QString::fromStdString(c.getFirstName()), QString::fromStdString(c.getMiddleName()),
            QString::fromStdString(c.getAddress()), QString::fromStdString(c.getBirthDate()),
            QString::fromStdString(c.getEmail()), numbers.join("\n"), types.join("\n")};
        for (int col = 0; col < values.size(); ++col) {
            auto* item = new QTableWidgetItem(values[col]);
            item->setToolTip(values[col]);
            table_->setItem(row, col, item);
        }
        if (c.getId() == previous) selected = row;
    }
    table_->resizeRowsToContents();
    table_->clearSelection();
    if (selected >= 0) table_->selectRow(selected);
    count_->setText(QString("Показано: %1 из %2").arg(table_->rowCount()).arg(static_cast<qulonglong>(book_.getContacts().size())));
    updateActions();
}

int MainWindow::selectedId() const {
    const auto selected = table_->selectedItems();
    if (selected.isEmpty()) return 0;
    const auto* item = table_->item(selected.first()->row(), 0);
    return item ? item->text().toInt() : 0;
}
void MainWindow::updateActions() {
    const bool selected = selectedId() > 0;
    editButton_->setEnabled(selected);
    removeButton_->setEnabled(selected);
}
void MainWindow::addContact() {
    ContactDialog dialog(Contact{}, this);
    if (dialog.exec() != QDialog::Accepted) return;
    std::string error;
    if (!book_.addContact(dialog.contact(), error)) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error));
        return;
    }
    refreshTable();
}
void MainWindow::editContact() {
    const int id = selectedId();
    const auto* contact = book_.findById(id);
    if (!contact) return;
    ContactDialog dialog(*contact, this);
    if (dialog.exec() != QDialog::Accepted) return;
    std::string error;
    if (!book_.editContact(id, dialog.contact(), error)) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error));
        return;
    }
    refreshTable();
}
void MainWindow::removeContact() {
    const int id = selectedId();
    if (!id) return;
    if (QMessageBox::question(this, "Удаление", "Удалить выбранный контакт?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    std::string error;
    if (!book_.removeContact(id, error)) {
        QMessageBox::warning(this, "Ошибка", QString::fromStdString(error));
        return;
    }
    refreshTable();
}
