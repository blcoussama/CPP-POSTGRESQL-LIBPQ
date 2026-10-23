#pragma once

#include <functional>
#include <stdexcept>
#include <string>

namespace school {

class ErreurConfiguration : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Paramètres de connexion PostgreSQL, lus dans les variables d'environnement PG_DB_*.
struct DbConfig {
    std::string host = "localhost";
    std::string port = "5432";
    std::string dbname;
    std::string user;
    std::string password;  // facultatif (méthode trust, peer ou fichier ~/.pgpass)
    std::string sslmode;   // facultatif (disable, prefer, require, verify-full...)
};

// Fonction de lecture de l'environnement : std::getenv en production, un faux environnement dans les tests.
// Elle renvoie nullptr quand la variable n'existe pas.
using LecteurEnv = std::function<const char*(const char*)>;

// Lit PG_DB_HOST, PG_DB_PORT, PG_DB_NAME, PG_DB_USER, PG_DB_PASSWORD et PG_DB_SSLMODE.
// PG_DB_NAME et PG_DB_USER sont obligatoires ; le port doit être un entier entre 1 et 65535.
// Lève ErreurConfiguration avec un message explicite sinon.
DbConfig charger_config(const LecteurEnv& lire_env);

}  // namespace school
