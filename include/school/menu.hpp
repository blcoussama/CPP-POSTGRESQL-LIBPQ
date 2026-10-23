#pragma once

#include "school/console.hpp"
#include "school/database.hpp"
#include "school/utilisateurs.hpp"

#include <optional>

namespace school {

// Menu interactif : un espace par rôle (administrateur, enseignant, parent, étudiant).
class Application {
public:
    Application(Database& db, Console& console);

    // Boucle principale ; renvoie le code de sortie du programme.
    int Executer();

private:
    std::optional<int> Connexion(TypeCompte type);
    void Initialiser_Premier_Admin();

    void Menu_Admin(int admin_id);
    void Menu_Enseignant(int enseignant_id);
    void Menu_Parent(int parent_id);
    void Menu_Etudiant(int etudiant_id);

    // Exécute une action et affiche les erreurs métier ou PostgreSQL sans quitter le programme.
    template <typename Action>
    void Proteger(Action&& action);

    std::string Lire_Nouveau_Mot_De_Passe();

    Database& db_;
    Console& console_;
};

}  // namespace school
