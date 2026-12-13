cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(PHONEBOOK_BUILD_GUI "Build Qt graphical application" ON)

add_library(phonebook_core
    phonenumber.h phonenumber.cpp
    contact.h contact.cpp
    validator.h validator.cpp
    istorage.h filestorage.h filestorage.cpp
    phonebook.h phonebook.cpp
)
target_include_directories(phonebook_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(PhoneBookConsole consolemain.cpp consoleui.h consoleui.cpp)
target_link_libraries(PhoneBookConsole PRIVATE phonebook_core)

if(PHONEBOOK_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
    add_executable(PhoneBook
        main.cpp mainwindow.h mainwindow.cpp
        contactdialog.h contactdialog.cpp
        databasestorage.h databasestorage.cpp
    )
    target_link_libraries(PhoneBook PRIVATE phonebook_core Qt6::Widgets Qt6::Sql)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(phonebook_tests tests/test_phonebook.cpp)
    target_link_libraries(phonebook_tests PRIVATE phonebook_core)
    add_test(NAME phonebook_tests COMMAND phonebook_tests)
endif()