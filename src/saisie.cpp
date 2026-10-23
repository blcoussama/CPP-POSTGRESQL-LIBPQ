#include "school/saisie.hpp"

#include <charconv>
#include <cmath>
#include <cstdio>

namespace school {

namespace {

bool est_espace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

bool est_chiffre(char c) {
    return c >= '0' && c <= '9';
}

}  // namespace

std::string trim(std::string_view texte) {
    std::size_t debut = 0;
    std::size_t fin = texte.size();
    while (debut < fin && est_espace(texte[debut])) {
        ++debut;
    }
    while (fin > debut && est_espace(texte[fin - 1])) {
        --fin;
    }
    return std::string(texte.substr(debut, fin - debut));
}

std::optional<int> parse_int(std::string_view texte) {
    const std::string nettoye = trim(texte);
    if (nettoye.empty()) {
        return std::nullopt;
    }
    std::size_t pos = 0;
    if (nettoye[0] == '-' || nettoye[0] == '+') {
        pos = 1;
    }
    if (pos == nettoye.size()) {
        return std::nullopt;
    }
    for (std::size_t i = pos; i < nettoye.size(); ++i) {
        if (!est_chiffre(nettoye[i])) {
            return std::nullopt;
        }
    }
    // from_chars n'accepte pas le signe '+'.
    const char* debut = nettoye.data() + (nettoye[0] == '+' ? 1 : 0);
    const char* fin = nettoye.data() + nettoye.size();
    int valeur = 0;
    auto [ptr, ec] = std::from_chars(debut, fin, valeur);
    if (ec != std::errc() || ptr != fin) {
        return std::nullopt;  // dépassement de capacité ou caractère inattendu
    }
    return valeur;
}

std::optional<int> parse_id(std::string_view texte) {
    auto valeur = parse_int(texte);
    if (!valeur || *valeur <= 0) {
        return std::nullopt;
    }
    return valeur;
}

std::optional<double> parse_note(std::string_view texte) {
    std::string nettoye = trim(texte);
    if (nettoye.empty() || nettoye.size() > 5) {
        return std::nullopt;  // "20.00" est la forme la plus longue acceptée
    }
    std::size_t separateurs = 0;
    std::size_t decimales = 0;
    for (char& c : nettoye) {
        if (c == ',') {
            c = '.';
        }
        if (c == '.') {
            ++separateurs;
        } else if (!est_chiffre(c)) {
            return std::nullopt;
        } else if (separateurs == 1) {
            ++decimales;
        }
    }
    if (separateurs > 1 || decimales > 2 || nettoye.front() == '.' || nettoye.back() == '.') {
        return std::nullopt;
    }
    double valeur = 0.0;
    const char* fin = nettoye.data() + nettoye.size();
    auto [ptr, ec] = std::from_chars(nettoye.data(), fin, valeur);
    if (ec != std::errc() || ptr != fin || !std::isfinite(valeur)) {
        return std::nullopt;
    }
    if (valeur < 0.0 || valeur > 20.0) {
        return std::nullopt;
    }
    return valeur;
}

std::string format_note(double note) {
    char tampon[32];
    std::snprintf(tampon, sizeof(tampon), "%.2f", note);
    return tampon;
}

bool est_email_valide(std::string_view email) {
    if (email.size() < 3 || email.size() > 254) {
        return false;
    }
    const auto arobase = email.find('@');
    if (arobase == std::string_view::npos || arobase == 0 || email.find('@', arobase + 1) != std::string_view::npos) {
        return false;
    }
    for (char c : email) {
        const auto u = static_cast<unsigned char>(c);
        if (u <= 0x20 || u == 0x7F) {
            return false;
        }
    }
    const std::string_view domaine = email.substr(arobase + 1);
    const auto point = domaine.find('.');
    return point != std::string_view::npos && point != 0 && domaine.back() != '.';
}

bool est_texte_valide(std::string_view texte, std::size_t longueur_max) {
    const std::string nettoye = trim(texte);
    if (nettoye.empty() || nettoye.size() > longueur_max) {
        return false;
    }
    for (char c : nettoye) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u == 0x7F) {
            return false;
        }
    }
    return true;
}

}  // namespace school
