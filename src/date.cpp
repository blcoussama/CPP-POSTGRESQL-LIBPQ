#include "school/date.hpp"

#include <charconv>
#include <cstdio>
#include <ctime>
#include <tuple>

namespace school {

namespace {

// Lit exactement `largeur` chiffres à partir de `pos`.
std::optional<int> lire_chiffres(std::string_view texte, std::size_t pos, std::size_t largeur) {
    if (pos + largeur > texte.size()) {
        return std::nullopt;
    }
    int valeur = 0;
    const char* debut = texte.data() + pos;
    const char* fin = debut + largeur;
    for (const char* c = debut; c != fin; ++c) {
        if (*c < '0' || *c > '9') {
            return std::nullopt;
        }
    }
    auto [ptr, ec] = std::from_chars(debut, fin, valeur);
    if (ec != std::errc() || ptr != fin) {
        return std::nullopt;
    }
    return valeur;
}

std::optional<Date> valider(int jour, int mois, int annee) {
    Date d{jour, mois, annee};
    if (!est_valide(d)) {
        return std::nullopt;
    }
    return d;
}

}  // namespace

bool operator==(const Date& a, const Date& b) {
    return a.jour == b.jour && a.mois == b.mois && a.annee == b.annee;
}

bool operator!=(const Date& a, const Date& b) {
    return !(a == b);
}

bool operator<(const Date& a, const Date& b) {
    return std::tie(a.annee, a.mois, a.jour) < std::tie(b.annee, b.mois, b.jour);
}

bool est_bissextile(int annee) {
    return (annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0;
}

int jours_dans_mois(int mois, int annee) {
    switch (mois) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return est_bissextile(annee) ? 29 : 28;
        default:
            return 0;
    }
}

bool est_valide(const Date& d) {
    if (d.annee < 1900 || d.annee > 2100) {
        return false;
    }
    if (d.mois < 1 || d.mois > 12) {
        return false;
    }
    return d.jour >= 1 && d.jour <= jours_dans_mois(d.mois, d.annee);
}

std::optional<Date> parse_date_fr(std::string_view texte) {
    // Formats acceptés : JJ/MM/AAAA ou J/M/AAAA.
    const auto slash1 = texte.find('/');
    if (slash1 == std::string_view::npos) {
        return std::nullopt;
    }
    const auto slash2 = texte.find('/', slash1 + 1);
    if (slash2 == std::string_view::npos || texte.find('/', slash2 + 1) != std::string_view::npos) {
        return std::nullopt;
    }
    const std::size_t lj = slash1;
    const std::size_t lm = slash2 - slash1 - 1;
    const std::size_t la = texte.size() - slash2 - 1;
    if (lj < 1 || lj > 2 || lm < 1 || lm > 2 || la != 4) {
        return std::nullopt;
    }
    auto j = lire_chiffres(texte, 0, lj);
    auto m = lire_chiffres(texte, slash1 + 1, lm);
    auto a = lire_chiffres(texte, slash2 + 1, la);
    if (!j || !m || !a) {
        return std::nullopt;
    }
    return valider(*j, *m, *a);
}

std::optional<Date> parse_date_sql(std::string_view texte) {
    if (texte.size() != 10 || texte[4] != '-' || texte[7] != '-') {
        return std::nullopt;
    }
    auto a = lire_chiffres(texte, 0, 4);
    auto m = lire_chiffres(texte, 5, 2);
    auto j = lire_chiffres(texte, 8, 2);
    if (!j || !m || !a) {
        return std::nullopt;
    }
    return valider(*j, *m, *a);
}

std::string to_sql(const Date& d) {
    char tampon[16];
    std::snprintf(tampon, sizeof(tampon), "%04d-%02d-%02d", d.annee, d.mois, d.jour);
    return tampon;
}

std::string to_fr(const Date& d) {
    char tampon[16];
    std::snprintf(tampon, sizeof(tampon), "%02d/%02d/%04d", d.jour, d.mois, d.annee);
    return tampon;
}

Date aujourd_hui() {
    const std::time_t maintenant = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &maintenant);
#else
    localtime_r(&maintenant, &local);
#endif
    return Date{local.tm_mday, local.tm_mon + 1, local.tm_year + 1900};
}

}  // namespace school
