#include "school/console.hpp"

#include "school/saisie.hpp"

#ifndef _WIN32
#include <termios.h>
#include <unistd.h>
#endif

namespace school {

namespace {

#ifndef _WIN32
// Désactive l'écho du terminal pendant la saisie d'un mot de passe et le rétablit même en cas d'exception.
class EchoDesactive {
public:
    EchoDesactive() {
        if (tcgetattr(STDIN_FILENO, &ancien_) == 0) {
            termios sans_echo = ancien_;
            sans_echo.c_lflag &= static_cast<tcflag_t>(~ECHO);
            actif_ = tcsetattr(STDIN_FILENO, TCSANOW, &sans_echo) == 0;
        }
    }
    ~EchoDesactive() {
        if (actif_) {
            tcsetattr(STDIN_FILENO, TCSANOW, &ancien_);
        }
    }
    EchoDesactive(const EchoDesactive&) = delete;
    EchoDesactive& operator=(const EchoDesactive&) = delete;

private:
    termios ancien_{};
    bool actif_ = false;
};
#endif

}  // namespace

Console::Console(std::istream& in, std::ostream& out, bool terminal) : in_(in), out_(out), terminal_(terminal) {}

std::string Console::lire_brut(const std::string& invite, bool secret) {
    out_ << invite << std::flush;
    std::string ligne;
    bool lu = false;
#ifndef _WIN32
    if (secret && terminal_) {
        EchoDesactive garde;
        lu = static_cast<bool>(std::getline(in_, ligne));
        out_ << '\n';
    } else {
        lu = static_cast<bool>(std::getline(in_, ligne));
    }
#else
    lu = static_cast<bool>(std::getline(in_, ligne));
#endif
    if (!lu) {
        out_ << '\n';
        throw FinDeSaisie();
    }
    if (!ligne.empty() && ligne.back() == '\r') {
        ligne.pop_back();  // fichiers de scénario au format Windows
    }
    if (!terminal_) {
        out_ << (secret ? std::string("********") : ligne) << '\n';
    }
    return ligne;
}

std::string Console::lire_ligne(const std::string& invite) {
    return trim(lire_brut(invite, false));
}

std::string Console::lire_secret(const std::string& invite) {
    return lire_brut(invite, true);
}

int Console::lire_choix(const std::string& invite, int min, int max) {
    for (;;) {
        auto choix = parse_int(lire_brut(invite, false));
        if (choix && *choix >= min && *choix <= max) {
            return *choix;
        }
        out_ << "Choix invalide : entrez un nombre entre " << min << " et " << max << ".\n";
    }
}

int Console::lire_id(const std::string& invite) {
    for (;;) {
        if (auto id = parse_id(lire_brut(invite, false))) {
            return *id;
        }
        out_ << "Identifiant invalide : entrez un entier strictement positif.\n";
    }
}

double Console::lire_note(const std::string& invite) {
    for (;;) {
        if (auto note = parse_note(lire_brut(invite, false))) {
            return *note;
        }
        out_ << "Note invalide : nombre entre 0 et 20, deux décimales au plus (ex. 15,5).\n";
    }
}

Date Console::lire_date(const std::string& invite) {
    for (;;) {
        if (auto date = parse_date_fr(trim(lire_brut(invite, false)))) {
            return *date;
        }
        out_ << "Date invalide : format JJ/MM/AAAA attendu (ex. 30/01/2025).\n";
    }
}

bool Console::confirmer(const std::string& invite) {
    const std::string reponse = trim(lire_brut(invite, false));
    return reponse == "o" || reponse == "O" || reponse == "oui" || reponse == "OUI";
}

}  // namespace school
