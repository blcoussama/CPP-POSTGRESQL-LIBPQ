#include "school/mot_de_passe.hpp"

#include <sodium.h>

namespace school {

void initialiser_crypto() {
    if (sodium_init() < 0) {
        throw ErreurCrypto("Initialisation de libsodium impossible.");
    }
}

bool mot_de_passe_acceptable(const std::string& mot_de_passe) {
    return mot_de_passe.size() >= kLongueurMinMotDePasse && mot_de_passe.size() <= kLongueurMaxMotDePasse;
}

std::string hacher_mot_de_passe(const std::string& mot_de_passe) {
    char empreinte[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(empreinte, mot_de_passe.data(), mot_de_passe.size(),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        throw ErreurCrypto("Hachage du mot de passe impossible (mémoire insuffisante).");
    }
    return std::string(empreinte);
}

bool verifier_mot_de_passe(const std::string& empreinte, const std::string& mot_de_passe) {
    if (empreinte.empty() || empreinte.size() >= crypto_pwhash_STRBYTES) {
        return false;
    }
    return crypto_pwhash_str_verify(empreinte.c_str(), mot_de_passe.data(), mot_de_passe.size()) == 0;
}

}  // namespace school
