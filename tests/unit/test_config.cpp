#include "school/config.hpp"

#include <gtest/gtest.h>

#include <map>
#include <string>

namespace {

// Faux environnement : remplace std::getenv pour tester tous les cas sans toucher au vrai environnement.
school::LecteurEnv env(const std::map<std::string, std::string>& variables) {
    return [variables](const char* nom) -> const char* {
        auto it = variables.find(nom);
        return it == variables.end() ? nullptr : it->second.c_str();
    };
}

}  // namespace

TEST(Config, ValeursParDefaut) {
    const auto config = school::charger_config(env({{"PG_DB_NAME", "school"}, {"PG_DB_USER", "school"}}));
    EXPECT_EQ(config.host, "localhost");
    EXPECT_EQ(config.port, "5432");
    EXPECT_EQ(config.dbname, "school");
    EXPECT_EQ(config.user, "school");
    EXPECT_TRUE(config.password.empty());
    EXPECT_TRUE(config.sslmode.empty());
}

TEST(Config, ToutesLesVariables) {
    const auto config = school::charger_config(env({{"PG_DB_HOST", "db.example"},
                                                    {"PG_DB_PORT", " 5433 "},
                                                    {"PG_DB_NAME", "ecole"},
                                                    {"PG_DB_USER", "app"},
                                                    {"PG_DB_PASSWORD", "p@ss word'"},
                                                    {"PG_DB_SSLMODE", "require"}}));
    EXPECT_EQ(config.host, "db.example");
    EXPECT_EQ(config.port, "5433");
    EXPECT_EQ(config.password, "p@ss word'");  // conservé tel quel (PQconnectdbParams, pas de concaténation)
    EXPECT_EQ(config.sslmode, "require");
}

TEST(Config, VariablesObligatoiresManquantes) {
    // Dans la version d'origine, std::string(getenv(...)) sur une variable absente était un comportement indéfini.
    EXPECT_THROW(school::charger_config(env({})), school::ErreurConfiguration);
    EXPECT_THROW(school::charger_config(env({{"PG_DB_NAME", "ecole"}})), school::ErreurConfiguration);
    EXPECT_THROW(school::charger_config(env({{"PG_DB_USER", "app"}})), school::ErreurConfiguration);
    EXPECT_THROW(school::charger_config(env({{"PG_DB_NAME", "  "}, {"PG_DB_USER", "app"}})),
                 school::ErreurConfiguration);
}

TEST(Config, PortInvalide) {
    for (const char* port : {"abc", "0", "65536", "-1", "54a"}) {
        EXPECT_THROW(
            school::charger_config(env({{"PG_DB_NAME", "e"}, {"PG_DB_USER", "u"}, {"PG_DB_PORT", port}})),
            school::ErreurConfiguration)
            << "port " << port;
    }
}
