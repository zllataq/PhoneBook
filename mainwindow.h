#pragma once
#include "phonebook.h"
#include <QMainWindow>
#include <QString>
#include <Qt>

class QComboBox;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QLabel;

class MainWindow : public QMainWindow {
public:
    MainWindow(PhoneBook& book, const QString& storageName, QWidget* parent = nullptr);
private:
    void refreshTable();
    void addContact();
    void editContact();
    void removeContact();
    int selectedId() const;
    void updateActions();

    PhoneBook& book_;
    QTableWidget* table_;
    QComboBox *field1_, *field2_;
    QLineEdit *query1_, *query2_;
    QPushButton *editButton_, *removeButton_;
    QLabel* count_;
    int sortColumn_ = 1;
    Qt::SortOrder sortOrder_ = Qt::AscendingOrder;
};
