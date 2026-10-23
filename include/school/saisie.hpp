#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

// Fonctions pures de validation et de conversion des saisies utilisateur.
// Elles remplacent les appels non vérifiés à atoi()/stoi() de la version d'origine.
namespace school {

std::string trim(std::string_view texte);

// Entier strict : toute la chaîne (hors espaces autour) doit être un entier tenant dans un int.
std::optional<int> parse_int(std::string_view texte);

// Identifiant de base de données : entier strictement positif.
std::optional<int> parse_id(std::string_view texte);

// Note sur 20 : "15", "15.5" ou "15,5" ; au plus deux décimales ; entre 0 et 20 inclus.
std::optional<double> parse_note(std::string_view texte);

// Formate une note avec deux décimales ("15.50").
std::string format_note(double note);

// Contrôle de forme d'une adresse e-mail (un seul '@', domaine avec un point, pas d'espace).
bool est_email_valide(std::string_view email);

// Texte non vide après trim, sans caractère de contrôle et d'au plus `longueur_max` octets.
bool est_texte_valide(std::string_view texte, std::size_t longueur_max);

}  // namespace school
