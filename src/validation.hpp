#pragma once

// Fonctions internes communes aux classes Admin, Enseignant, Parent et Etudiant.

#include "school/database.hpp"
#include "school/date.hpp"
#include "school/modeles.hpp"
#include "school/mot_de_passe.hpp"
#include "school/saisie.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace school::detail {

inline std::string exiger_texte(const std::string& valeur, std::size_t longueur_max, const std::string& champ) {
    if (!est_texte_valide(valeur, longueur_max)) {
        throw ErreurMetier(champ + " invalide : texte non vide de " + std::to_string(longueur_max) +
                           " caractères au plus attendu.");
    }
    return trim(valeur);
}

inline std::string exiger_nom(const std::string& nom) {
    return exiger_texte(nom, kLongueurMaxNom, "Nom");
}

// Les e-mails sont normalisés en minuscules pour que la connexion ne dépende pas de la casse.
inline std::string normaliser_email(const std::string& email) {
    std::string normalise = trim(email);
    std::transform(normalise.begin(), normalise.end(), normalise.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return normalise;
}

inline std::string exiger_email(const std::string& email) {
    std::string normalise = normaliser_email(email);
    if (!est_email_valide(normalise)) {
        throw ErreurMetier("Adresse e-mail invalide : \"" + normalise + "\".");
    }
    return normalise;
}

inline std::string exiger_empreinte(const std::string& mdp) {
    if (!mot_de_passe_acceptable(mdp)) {
        throw ErreurMetier("Mot de passe refusé : " + std::to_string(kLongueurMinMotDePasse) + " à " +
                           std::to_string(kLongueurMaxMotDePasse) + " caractères attendus.");
    }
    return hacher_mot_de_passe(mdp);
}

inline void exiger_date(const Date& date, const std::string& champ) {
    if (!est_valide(date)) {
        throw ErreurMetier(champ + " invalide.");
    }
}

// Vérifie qu'une ligne existe. `sql` est une requête constante du programme avec un seul paramètre $1.
inline void exiger_existence(Database& db, const char* sql, int id, const std::string& message) {
    if (db.executer(sql, {param(id)}).lignes() == 0) {
        throw ErreurMetier(message + " (ID " + std::to_string(id) + ").");
    }
}

}  // namespace school::detail
