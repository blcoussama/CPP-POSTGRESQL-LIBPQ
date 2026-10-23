#pragma once

#include "school/config.hpp"

#include <libpq-fe.h>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace school {

// Erreur renvoyée par PostgreSQL (ou par libpq). `sqlstate()` contient le code SQLSTATE quand il existe.
class ErreurBaseDeDonnees : public std::runtime_error {
public:
    explicit ErreurBaseDeDonnees(const std::string& message, std::string sqlstate = {});

    const std::string& sqlstate() const noexcept { return sqlstate_; }
    bool violation_unicite() const noexcept { return sqlstate_ == "23505"; }
    bool violation_cle_etrangere() const noexcept { return sqlstate_ == "23503"; }
    bool violation_contrainte_check() const noexcept { return sqlstate_ == "23514"; }

private:
    std::string sqlstate_;
};

// Échec de l'ouverture de la connexion.
class ErreurConnexion : public ErreurBaseDeDonnees {
public:
    using ErreurBaseDeDonnees::ErreurBaseDeDonnees;
};

// Valeur d'un paramètre $n : std::nullopt correspond à NULL en SQL.
using Parametre = std::optional<std::string>;

inline Parametre param(int valeur) { return std::to_string(valeur); }
inline Parametre param(const std::string& valeur) { return valeur; }
inline Parametre param(const char* valeur) { return std::string(valeur); }
inline Parametre param(const std::optional<int>& valeur) {
    return valeur ? Parametre(std::to_string(*valeur)) : std::nullopt;
}

// Résultat d'une requête. Possède le PGresult et appelle PQclear automatiquement (RAII).
class Resultat {
public:
    explicit Resultat(PGresult* resultat);

    int lignes() const;
    int lignes_affectees() const;  // nombre de lignes touchées par INSERT/UPDATE/DELETE
    bool est_null(int ligne, int colonne) const;
    std::string texte(int ligne, int colonne) const;
    int entier(int ligne, int colonne) const;  // conversion vérifiée, lève ErreurBaseDeDonnees
    std::optional<int> entier_optionnel(int ligne, int colonne) const;

private:
    void verifier_position(int ligne, int colonne) const;

    struct Liberateur {
        void operator()(PGresult* r) const noexcept { PQclear(r); }
    };
    std::unique_ptr<PGresult, Liberateur> resultat_;
};

// Connexion PostgreSQL (RAII). Toutes les requêtes passent par PQexecParams :
// les valeurs saisies ne sont jamais concaténées dans le texte SQL.
class Database {
public:
    explicit Database(const DbConfig& config);  // lève ErreurConnexion si la connexion échoue
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Exécute une seule instruction SQL avec des paramètres $1, $2, ...
    // Lève ErreurBaseDeDonnees si PostgreSQL renvoie une erreur.
    Resultat executer(const std::string& sql, const std::vector<Parametre>& parametres = {});

    PGconn* connexion() noexcept { return conn_; }

private:
    PGconn* conn_ = nullptr;
};

// Transaction RAII : ROLLBACK automatique si valider() n'a pas été appelé.
class Transaction {
public:
    explicit Transaction(Database& db);
    ~Transaction();

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void valider();

private:
    Database& db_;
    bool active_ = true;
};

}  // namespace school
