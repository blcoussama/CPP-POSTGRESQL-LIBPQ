#include "school/config.hpp"

#include "school/saisie.hpp"

#include <optional>

namespace school {

namespace {

// Renvoie la valeur (trimée) d'une variable, ou std::nullopt si elle est absente ou vide.
std::optional<std::string> lire(const LecteurEnv& lire_env, const char* nom) {
    const char* valeur = lire_env(nom);
    if (valeur == nullptr) {
        return std::nullopt;
    }
    std::string texte = trim(valeur);
    if (texte.empty()) {
        return std::nullopt;
    }
    return texte;
}

}  // namespace

DbConfig charger_config(const LecteurEnv& lire_env) {
    DbConfig config;

    if (auto host = lire(lire_env, "PG_DB_HOST")) {
        config.host = *host;
    }
    if (auto port = lire(lire_env, "PG_DB_PORT")) {
        auto numero = parse_int(*port);
        if (!numero || *numero < 1 || *numero > 65535) {
            throw ErreurConfiguration("PG_DB_PORT doit être un entier entre 1 et 65535 (valeur reçue : \"" + *port + "\").");
        }
        config.port = std::to_string(*numero);
    }

    auto dbname = lire(lire_env, "PG_DB_NAME");
    if (!dbname) {
        throw ErreurConfiguration("Variable d'environnement PG_DB_NAME manquante (nom de la base PostgreSQL).");
    }
    config.dbname = *dbname;

    auto user = lire(lire_env, "PG_DB_USER");
    if (!user) {
        throw ErreurConfiguration("Variable d'environnement PG_DB_USER manquante (utilisateur PostgreSQL).");
    }
    config.user = *user;

    // Le mot de passe n'est pas trimé : des espaces peuvent en faire partie.
    if (const char* password = lire_env("PG_DB_PASSWORD"); password != nullptr) {
        config.password = password;
    }
    if (auto sslmode = lire(lire_env, "PG_DB_SSLMODE")) {
        config.sslmode = *sslmode;
    }
    return config;
}

}  // namespace school
