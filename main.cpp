#include "consoleui.h"
#include "filestorage.h"
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char* argv[])
{
    const std::string path = argc > 1 ? argv[1] : "contacts.txt";

    PhoneBook book(std::make_unique<FileStorage>(path));

    std::string error;

    if (!book.load(error))
    {
        std::cerr << "Ошибка загрузки: " << error << '\n';
        return 1;
    }

    std::cout << "Файл контактов: " << path << '\n';

    ConsoleUI ui(book);
    ui.run();

    return 0;
}