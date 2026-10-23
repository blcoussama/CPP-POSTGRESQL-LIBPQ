#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace school {

// Date calendaire simple (sans heure), comme dans la version d'origine du projet.
struct Date {
    int jour = 0;
    int mois = 0;
    int annee = 0;
};

bool operator==(const Date& a, const Date& b);
bool operator!=(const Date& a, const Date& b);
bool operator<(const Date& a, const Date& b);

bool est_bissextile(int annee);
int jours_dans_mois(int mois, int annee);

// Vrai si la date existe dans le calendrier et si l'année est comprise entre 1900 et 2100.
bool est_valide(const Date& d);

// "JJ/MM/AAAA" (saisie utilisateur). Renvoie std::nullopt si le format ou la date est invalide.
std::optional<Date> parse_date_fr(std::string_view texte);

// "AAAA-MM-JJ" (format renvoyé par PostgreSQL pour une colonne DATE).
std::optional<Date> parse_date_sql(std::string_view texte);

std::string to_sql(const Date& d);  // "AAAA-MM-JJ"
std::string to_fr(const Date& d);   // "JJ/MM/AAAA"

// Date du jour (heure locale).
Date aujourd_hui();

}  // namespace school
