#include "databasestorage.h"
#include "validator.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <utility>

DatabaseStorage::DatabaseStorage(const DatabaseConfig& config)
    : config_(config), connectionName_(QUuid::createUuid().toString()) {}

DatabaseStorage::~DatabaseStorage() {
    if (db_.isValid()) db_.close();
    db_ = QSqlDatabase();
    if (QSqlDatabase::contains(connectionName_)) QSqlDatabase::removeDatabase(connectionName_);
}

bool DatabaseStorage::connect(std::string& error) {
    if (db_.isOpen()) { error.clear(); return true; }
    if (!QSqlDatabase::isDriverAvailable("QPSQL")) {
        error = "Драйвер QPSQL не найден. Установите драйвер PostgreSQL для используемой версии Qt.";
        return false;
    }
    if (!db_.isValid()) db_ = QSqlDatabase::addDatabase("QPSQL", connectionName_);
    db_.setHostName(config_.host);
    db_.setPort(config_.port);
    db_.setDatabaseName(config_.database);
    db_.setUserName(config_.user);
    db_.setPassword(config_.password);
    if (!db_.open()) { error = db_.lastError().text().toStdString(); return false; }
    error.clear();
    return true;
}

bool DatabaseStorage::initialize(std::string& error) {
    if (!connect(error)) return false;
    if (!db_.transaction()) { error = db_.lastError().text().toStdString(); return false; }
    QSqlQuery query(db_);
    if (!query.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS phonebook_contacts (
            id INTEGER PRIMARY KEY CHECK (id > 0),
            first_name TEXT NOT NULL,
            last_name TEXT NOT NULL,
            middle_name TEXT NOT NULL,
            address TEXT NOT NULL,
            birth_date DATE,
            email TEXT NOT NULL
        )
    )SQL") || !query.exec(R"SQL(
        CREATE TABLE IF NOT EXISTS phonebook_phones (
            contact_id INTEGER NOT NULL REFERENCES phonebook_contacts(id) ON DELETE CASCADE,
            position INTEGER NOT NULL CHECK (position >= 0),
            number TEXT NOT NULL,
            phone_type INTEGER NOT NULL CHECK (phone_type BETWEEN 1 AND 3),
            PRIMARY KEY (contact_id, position)
        )
    )SQL")) {
        error = query.lastError().text().toStdString();
        query.finish(); db_.rollback(); return false;
    }
    query.finish();
    if (!db_.commit()) { error = db_.lastError().text().toStdString(); db_.rollback(); return false; }
    error.clear();
    return true;
}

bool DatabaseStorage::load(std::vector<Contact>& contacts, std::string& error) {
    if (!initialize(error)) return false;
    QSqlQuery query(db_);
    // Один SELECT читает согласованный снимок контактов и их телефонов.
    if (!query.exec(R"SQL(
        SELECT c.id, c.first_name, c.last_name, c.middle_name, c.address,
               COALESCE(to_char(c.birth_date, 'DD.MM.YYYY'), ''), c.email,
               p.number, p.phone_type
        FROM phonebook_contacts c
        LEFT JOIN phonebook_phones p ON c.id = p.contact_id
        ORDER BY c.id, p.position
    )SQL")) { error = query.lastError().text().toStdString(); return false; }
    std::vector<Contact> result;
    while (query.next()) {
        const int id = query.value(0).toInt();
        if (result.empty() || result.back().getId() != id) {
            Contact c;
            c.setId(id);
            c.setFirstName(query.value(1).toString().toStdString());
            c.setLastName(query.value(2).toString().toStdString());
            c.setMiddleName(query.value(3).toString().toStdString());
            c.setAddress(query.value(4).toString().toStdString());
            c.setBirthDate(query.value(5).toString().toStdString());
            c.setEmail(query.value(6).toString().toStdString());
            result.push_back(std::move(c));
        }
        if (!query.value(7).isNull()) {
            result.back().addPhone(PhoneNumber(query.value(7).toString().toStdString(),
                static_cast<PhoneType>(query.value(8).toInt())));
        }
    }
    if (query.lastError().isValid()) { error = query.lastError().text().toStdString(); return false; }
    for (auto& c : result) {
        if (!Validator::validateContact(c, error)) {
            error = "Некорректный контакт в БД: " + error;
            return false;
        }
    }
    contacts = std::move(result);
    error.clear();
    return true;
}

bool DatabaseStorage::save(const std::vector<Contact>& contacts, std::string& error) {
    if (!connect(error)) return false;
    if (!db_.transaction()) { error = db_.lastError().text().toStdString(); return false; }
    // IStorage сохраняет всю коллекцию. Транзакция предотвращает частичную запись.
    QSqlQuery clear(db_), insertContact(db_), insertPhone(db_);
    auto fail = [&](const QSqlError& sqlError) {
        error = sqlError.text().toStdString();
        clear.finish(); insertContact.finish(); insertPhone.finish();
        db_.rollback();
        return false;
    };
    if (!clear.exec("LOCK TABLE phonebook_contacts, phonebook_phones IN EXCLUSIVE MODE"))
        return fail(clear.lastError());
    if (!clear.exec("DELETE FROM phonebook_contacts")) return fail(clear.lastError());
    clear.finish();
    if (!insertContact.prepare(R"SQL(
        INSERT INTO phonebook_contacts (id, first_name, last_name, middle_name, address, birth_date, email)
        VALUES (:id, :first, :last, :middle, :address, CAST(NULLIF(:birth, '') AS date), :email)
    )SQL")) return fail(insertContact.lastError());
    if (!insertPhone.prepare(R"SQL(
        INSERT INTO phonebook_phones (contact_id, position, number, phone_type)
        VALUES (:id, :position, :number, :type)
    )SQL")) return fail(insertPhone.lastError());
    for (const auto& c : contacts) {
        // Пустая дата хранится как NULL, непустая — как DATE (ISO 8601).
        const auto d = c.getBirthDate();
        const auto iso = d.empty() ? std::string{} : d.substr(6,4) + "-" + d.substr(3,2) + "-" + d.substr(0,2);
        insertContact.bindValue(":id", c.getId());
        insertContact.bindValue(":first", QString::fromStdString(c.getFirstName()));
        insertContact.bindValue(":last", QString::fromStdString(c.getLastName()));
        // fromStdString(empty) may produce a null QString; SQL NOT NULL needs an empty string.
        insertContact.bindValue(":middle", c.getMiddleName().empty() ? QStringLiteral("") : QString::fromStdString(c.getMiddleName()));
        insertContact.bindValue(":address", c.getAddress().empty() ? QStringLiteral("") : QString::fromStdString(c.getAddress()));
        insertContact.bindValue(":birth", iso.empty() ? QStringLiteral("") : QString::fromStdString(iso));
        insertContact.bindValue(":email", QString::fromStdString(c.getEmail()));
        if (!insertContact.exec()) return fail(insertContact.lastError());
        insertContact.finish();
        int position = 0;
        for (const auto& p : c.getPhones()) {
            insertPhone.bindValue(":id", c.getId());
            insertPhone.bindValue(":position", position++);
            insertPhone.bindValue(":number", QString::fromStdString(p.getNumber()));
            insertPhone.bindValue(":type", static_cast<int>(p.getType()));
            if (!insertPhone.exec()) return fail(insertPhone.lastError());
            insertPhone.finish();
        }
    }
    if (!db_.commit()) { error = db_.lastError().text().toStdString(); db_.rollback(); return false; }
    error.clear();
    return true;
}
