#pragma once

#include "school/date.hpp"

#include <exception>
#include <istream>
#include <ostream>
#include <string>

namespace school {

// Levée quand l'entrée standard est fermée (Ctrl+D ou fin d'un script) : le programme s'arrête proprement.
class FinDeSaisie : public std::exception {
public:
    const char* what() const noexcept override { return "fin de la saisie"; }
};

// Lecture des saisies avec validation. Chaque lecture redemande la valeur tant qu'elle est invalide.
// Quand l'entrée n'est pas un terminal (script, tube), la valeur lue est réaffichée pour que la trace
// reste lisible ; un mot de passe est alors remplacé par des astérisques.
class Console {
public:
    Console(std::istream& in, std::ostream& out, bool terminal);

    std::ostream& out() { return out_; }

    std::string lire_ligne(const std::string& invite);
    std::string lire_secret(const std::string& invite);  // sans écho dans un terminal
    int lire_choix(const std::string& invite, int min, int max);
    int lire_id(const std::string& invite);
    double lire_note(const std::string& invite);
    Date lire_date(const std::string& invite);
    bool confirmer(const std::string& invite);  // "o" / "oui" -> true

private:
    std::string lire_brut(const std::string& invite, bool secret);

    std::istream& in_;
    std::ostream& out_;
    bool terminal_;
};

}  // namespace school
