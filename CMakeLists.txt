cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(phonebook_core
    phonenumber.h phonenumber.cpp
    contact.h contact.cpp
    validator.h validator.cpp
    istorage.h filestorage.h filestorage.cpp
    phonebook.h phonebook.cpp
)
target_include_directories(phonebook_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(PhoneBook main.cpp consoleui.h consoleui.cpp)
target_link_libraries(PhoneBook PRIVATE phonebook_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(phonebook_tests tests/test_phonebook.cpp)
    target_link_libraries(phonebook_tests PRIVATE phonebook_core)
    add_test(NAME phonebook_tests COMMAND phonebook_tests)
endif()
