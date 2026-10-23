#include "school/database.hpp"

#include "school/saisie.hpp"

#include <utility>

namespace school {

namespace {

std::string nettoyer_message(const char* message) {
    return message == nullptr ? std::string("erreur inconnue") : trim(message);
}

}  // namespace

ErreurBaseDeDonnees::ErreurBaseDeDonnees(const std::string& message, std::string sqlstate)
    : std::runtime_error(message), sqlstate_(std::move(sqlstate)) {}

// ---------------------------------------------------------------- Resultat

Resultat::Resultat(PGresult* resultat) : resultat_(resultat) {}

int Resultat::lignes() const {
    return PQntuples(resultat_.get());
}

int Resultat::lignes_affectees() const {
    const char* texte = PQcmdTuples(resultat_.get());
    auto nombre = parse_int(texte == nullptr ? "" : texte);
    return nombre.value_or(0);
}

void Resultat::verifier_position(int ligne, int colonne) const {
    if (ligne < 0 || ligne >= PQntuples(resultat_.get()) || colonne < 0 || colonne >= PQnfields(resultat_.get())) {
        throw ErreurBaseDeDonnees("Accès hors limites au résultat (ligne " + std::to_string(ligne) +
                                  ", colonne " + std::to_string(colonne) + ").");
    }
}

bool Resultat::est_null(int ligne, int colonne) const {
    verifier_position(ligne, colonne);
    return PQgetisnull(resultat_.get(), ligne, colonne) == 1;
}

std::string Resultat::texte(int ligne, int colonne) const {
    verifier_position(ligne, colonne);
    return PQgetvalue(resultat_.get(), ligne, colonne);
}

int Resultat::entier(int ligne, int colonne) const {
    auto valeur = entier_optionnel(ligne, colonne);
    if (!valeur) {
        throw ErreurBaseDeDonnees("Valeur entière attendue, NULL reçu (colonne " + std::to_string(colonne) + ").");
    }
    return *valeur;
}

std::optional<int> Resultat::entier_optionnel(int ligne, int colonne) const {
    if (est_null(ligne, colonne)) {
        return std::nullopt;
    }
    const std::string brut = texte(ligne, colonne);
    auto valeur = parse_int(brut);
    if (!valeur) {
        throw ErreurBaseDeDonnees("Valeur entière invalide reçue de PostgreSQL : \"" + brut + "\".");
    }
    return valeur;
}

// ---------------------------------------------------------------- Database

Database::Database(const DbConfig& config) {
    // PQconnectdbParams évite de construire une chaîne "clé=valeur" à la main
    // (un mot de passe contenant une espace ou une apostrophe casserait la chaîne).
    std::vector<const char*> cles;
    std::vector<const char*> valeurs;
    auto ajouter = [&](const char* cle, const std::string& valeur) {
        if (!valeur.empty()) {
            cles.push_back(cle);
            valeurs.push_back(valeur.c_str());
        }
    };
    ajouter("host", config.host);
    ajouter("port", config.port);
    ajouter("dbname", config.dbname);
    ajouter("user", config.user);
    ajouter("password", config.password);
    ajouter("sslmode", config.sslmode);
    const std::string encodage = "UTF8";
    const std::string application = "school_cli";
    const std::string delai = "10";
    ajouter("client_encoding", encodage);
    ajouter("application_name", application);
    ajouter("connect_timeout", delai);
    cles.push_back(nullptr);
    valeurs.push_back(nullptr);

    conn_ = PQconnectdbParams(cles.data(), valeurs.data(), 0);
    if (conn_ == nullptr) {
        throw ErreurConnexion("libpq n'a pas pu allouer la connexion (mémoire insuffisante).");
    }
    if (PQstatus(conn_) != CONNECTION_OK) {
        std::string message = nettoyer_message(PQerrorMessage(conn_));
        PQfinish(conn_);
        conn_ = nullptr;
        throw ErreurConnexion(message);
    }
}

Database::~Database() {
    if (conn_ != nullptr) {
        PQfinish(conn_);
    }
}

Resultat Database::executer(const std::string& sql, const std::vector<Parametre>& parametres) {
    std::vector<const char*> valeurs;
    valeurs.reserve(parametres.size());
    for (const auto& p : parametres) {
        valeurs.push_back(p ? p->c_str() : nullptr);
    }

    PGresult* brut = PQexecParams(conn_, sql.c_str(), static_cast<int>(valeurs.size()),
                                  nullptr,  // types déduits par le serveur (ou forcés par $n::type)
                                  valeurs.empty() ? nullptr : valeurs.data(),
                                  nullptr, nullptr,
                                  0);  // résultats au format texte
    if (brut == nullptr) {
        throw ErreurBaseDeDonnees(nettoyer_message(PQerrorMessage(conn_)));
    }
    Resultat resultat(brut);

    const ExecStatusType statut = PQresultStatus(brut);
    if (statut != PGRES_COMMAND_OK && statut != PGRES_TUPLES_OK) {
        const char* etat = PQresultErrorField(brut, PG_DIAG_SQLSTATE);
        throw ErreurBaseDeDonnees(nettoyer_message(PQresultErrorMessage(brut)), etat == nullptr ? "" : etat);
    }
    return resultat;
}

// ---------------------------------------------------------------- Transaction

Transaction::Transaction(Database& db) : db_(db) {
    db_.executer("BEGIN");
}

Transaction::~Transaction() {
    if (active_) {
        try {
            db_.executer("ROLLBACK");
        } catch (...) {
            // Un destructeur ne doit pas lever d'exception ; la connexion est sans doute perdue.
        }
    }
}

void Transaction::valider() {
    db_.executer("COMMIT");
    active_ = false;
}

}  // namespace school
