#include "school/utilisateurs.hpp"

#include <utility>

namespace school {

std::string libelle(TypeCompte type) {
    switch (type) {
        case TypeCompte::Admin: return "administrateur";
        case TypeCompte::Enseignant: return "enseignant";
        case TypeCompte::Parent: return "parent";
        case TypeCompte::Etudiant: return "étudiant";
    }
    return "compte";
}

Utilisateur::Utilisateur(int id, std::string nom, std::string email)
    : nom_(std::move(nom)), email_(std::move(email)), utilisateur_id_(id) {}

}  // namespace school
