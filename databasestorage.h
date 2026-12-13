#pragma once
#include "istorage.h"
#include <QSqlDatabase>
#include <QString>

struct DatabaseConfig {
    QString host;
    int port = 5432;
    QString database;
    QString user;
    QString password;
};

class DatabaseStorage : public IStorage {
public:
    explicit DatabaseStorage(const DatabaseConfig& config);
    ~DatabaseStorage() override;
    DatabaseStorage(const DatabaseStorage&) = delete;
    DatabaseStorage& operator=(const DatabaseStorage&) = delete;
    bool connect(std::string& error);
    bool initialize(std::string& error);
    bool load(std::vector<Contact>& contacts, std::string& error) override;
    bool save(const std::vector<Contact>& contacts, std::string& error) override;
private:
    DatabaseConfig config_;
    QString connectionName_;
    QSqlDatabase db_;
};
