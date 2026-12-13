#include "mainwindow.h"
#include "databasestorage.h"
#include "filestorage.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QDir>
#include <QMessageBox>
#include <memory>
#include <string>
#include <utility>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("PhoneBook");
    QCommandLineParser parser;
    parser.setApplicationDescription("Телефонный справочник");
    parser.addHelpOption();
    const QCommandLineOption storageOption("storage", "Хранилище: file или postgres", "type", "file");
    const QCommandLineOption fileOption("file", "Путь к файлу контактов", "path", "contacts.txt");
    parser.addOption(storageOption);
    parser.addOption(fileOption);
    parser.process(app);

    std::unique_ptr<IStorage> storage;
    QString storageName;
    const QString mode = parser.value(storageOption);
    if (mode == "file") {
        const auto path = QDir::current().absoluteFilePath(parser.value(fileOption));
        storage = std::make_unique<FileStorage>(path.toStdString());
        storageName = "Файл: " + path;
    } else if (mode == "postgres") {
        DatabaseConfig config;
        config.host = qEnvironmentVariable("PHONEBOOK_DB_HOST", "localhost");
        config.database = qEnvironmentVariable("PHONEBOOK_DB_NAME", "phonebook");
        config.user = qEnvironmentVariable("PHONEBOOK_DB_USER", "postgres");
        config.password = qEnvironmentVariable("PHONEBOOK_DB_PASSWORD");
        bool ok = false;
        config.port = qEnvironmentVariable("PHONEBOOK_DB_PORT", "5432").toInt(&ok);
        if (!ok || config.port < 1 || config.port > 65535) {
            QMessageBox::critical(nullptr, "Ошибка", "Некорректный порт PostgreSQL.");
            return 1;
        }
        storageName = "PostgreSQL: " + config.database;
        storage = std::make_unique<DatabaseStorage>(config);
    } else {
        QMessageBox::critical(nullptr, "Ошибка", "Допустимые значения --storage: file, postgres.");
        return 1;
    }
    PhoneBook book(std::move(storage));
    std::string error;
    if (!book.load(error)) {
        QMessageBox::critical(nullptr, "Ошибка загрузки", QString::fromStdString(error));
        return 1;
    }
    MainWindow window(book, storageName);
    window.show();
    return app.exec();
}
