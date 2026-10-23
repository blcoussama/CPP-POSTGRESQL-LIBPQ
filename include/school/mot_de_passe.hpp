#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

// Hachage des mots de passe avec libsodium : crypto_pwhash_str (Argon2id, sel aléatoire,
// paramètres « interactifs » recommandés par libsodium). Seule l'empreinte est stockée en base.
namespace school {

class ErreurCrypto : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

constexpr std::size_t kLongueurMinMotDePasse = 8;
constexpr std::size_t kLongueurMaxMotDePasse = 128;

// À appeler une fois au démarrage (sodium_init). Lève ErreurCrypto en cas d'échec.
void initialiser_crypto();

// Vrai si la longueur du mot de passe est comprise entre 8 et 128 octets.
bool mot_de_passe_acceptable(const std::string& mot_de_passe);

// Renvoie une empreinte au format "$argon2id$v=19$m=...,t=...,p=...$sel$hash".
std::string hacher_mot_de_passe(const std::string& mot_de_passe);

// Vérifie un mot de passe contre une empreinte (comparaison en temps constant dans libsodium).
bool verifier_mot_de_passe(const std::string& empreinte, const std::string& mot_de_passe);

}  // namespace school
