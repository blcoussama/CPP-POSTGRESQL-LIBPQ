cmake_minimum_required(VERSION 3.20)

project(CppPostgresqlLibpq
    VERSION 1.0.0
    DESCRIPTION "Gestion scolaire en C++ avec PostgreSQL (libpq) et libsodium"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Type de build" FORCE)
endif()

option(SCHOOL_BUILD_TESTS "Construire les tests (GoogleTest téléchargé au configure)" ON)
option(SCHOOL_WARNINGS_AS_ERRORS "Traiter les avertissements du compilateur comme des erreurs" OFF)

# --- Dépendances : libpq (paquet libpq-dev) et libsodium (paquet libsodium-dev)
find_package(PostgreSQL REQUIRED)

find_path(SODIUM_INCLUDE_DIR sodium.h)
find_library(SODIUM_LIBRARY NAMES sodium libsodium)
if(NOT SODIUM_INCLUDE_DIR OR NOT SODIUM_LIBRARY)
    message(FATAL_ERROR "libsodium introuvable : installez libsodium-dev (Debian/Ubuntu) ou libsodium (vcpkg, brew).")
endif()
add_library(sodium::sodium UNKNOWN IMPORTED)
set_target_properties(sodium::sodium PROPERTIES
    IMPORTED_LOCATION "${SODIUM_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${SODIUM_INCLUDE_DIR}")

# --- Bibliothèque métier (réutilisée par l'exécutable et par les tests)
add_library(school_core STATIC
    src/admin.cpp
    src/authentification.cpp
    src/config.cpp
    src/console.cpp
    src/database.cpp
    src/date.cpp
    src/enseignant.cpp
    src/etudiant.cpp
    src/menu.cpp
    src/modeles.cpp
    src/mot_de_passe.cpp
    src/parent.cpp
    src/saisie.cpp
    src/utilisateur.cpp)
target_include_directories(school_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(school_core PUBLIC PostgreSQL::PostgreSQL sodium::sodium)

if(MSVC)
    set(SCHOOL_WARNINGS /W4 /utf-8)
    set(SCHOOL_WERROR /WX)
else()
    set(SCHOOL_WARNINGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
    set(SCHOOL_WERROR -Werror)
endif()
target_compile_options(school_core PRIVATE ${SCHOOL_WARNINGS})
if(SCHOOL_WARNINGS_AS_ERRORS)
    target_compile_options(school_core PRIVATE ${SCHOOL_WERROR})
endif()

# --- Programme interactif
add_executable(school_cli src/main.cpp)
target_link_libraries(school_cli PRIVATE school_core)
target_compile_options(school_cli PRIVATE ${SCHOOL_WARNINGS})
if(SCHOOL_WARNINGS_AS_ERRORS)
    target_compile_options(school_cli PRIVATE ${SCHOOL_WERROR})
endif()

if(SCHOOL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
