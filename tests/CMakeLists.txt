include(FetchContent)

# GoogleTest épinglé sur une version publiée (archive vérifiée par son SHA-256).
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# --- Tests unitaires : fonctions pures, aucune base de données nécessaire
add_executable(unit_tests
    unit/test_config.cpp
    unit/test_console.cpp
    unit/test_date.cpp
    unit/test_mot_de_passe.cpp
    unit/test_saisie.cpp)
target_link_libraries(unit_tests PRIVATE school_core GTest::gtest_main)
gtest_discover_tests(unit_tests PROPERTIES LABELS unit)

# --- Tests d'intégration : classes métier contre un vrai PostgreSQL (variables PG_DB_*)
add_executable(integration_tests integration/test_scolarite.cpp)
target_link_libraries(integration_tests PRIVATE school_core GTest::gtest_main)
target_compile_definitions(integration_tests PRIVATE SCHOOL_SQL_DIR="${PROJECT_SOURCE_DIR}/sql")
gtest_discover_tests(integration_tests
    PROPERTIES LABELS integration
    DISCOVERY_MODE PRE_TEST)

# --- Test de bout en bout : scénario complet joué dans le menu interactif (script bash + psql)
add_test(NAME e2e_menu
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/e2e/scenario_menu.sh $<TARGET_FILE:school_cli> ${PROJECT_SOURCE_DIR}/sql)
set_tests_properties(e2e_menu PROPERTIES LABELS "integration;e2e" SKIP_RETURN_CODE 77)
