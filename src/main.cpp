// Gestion scolaire en C++ avec PostgreSQL (libpq) : point d'entrée.

#include "school/config.hpp"
#include "school/console.hpp"
#include "school/database.hpp"
#include "school/menu.hpp"
#include "school/mot_de_passe.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace {

void afficher_aide() {
    std::cout << "Usage : school_cli [--hash-password | --help]\n\n"
                 "Sans option : menu interactif (administrateur, enseignant, parent, étudiant).\n"
                 "  --hash-password  lit un mot de passe sur l'entrée standard et affiche son empreinte Argon2id\n"
                 "                   (utile pour préparer des comptes dans un script SQL).\n\n"
                 "Variables d'environnement :\n"
                 "  PG_DB_HOST      hôte PostgreSQL (défaut : localhost)\n"
                 "  PG_DB_PORT      port (défaut : 5432)\n"
                 "  PG_DB_NAME      nom de la base (obligatoire)\n"
                 "  PG_DB_USER      utilisateur (obligatoire)\n"
                 "  PG_DB_PASSWORD  mot de passe (facultatif)\n"
                 "  PG_DB_SSLMODE   mode SSL libpq (facultatif : disable, require, verify-full...)\n";
}

bool entree_est_un_terminal() {
#ifndef _WIN32
    return isatty(STDIN_FILENO) == 1;
#else
    return true;
#endif
}

int hacher_depuis_entree() {
    std::string mdp;
    if (!std::getline(std::cin, mdp)) {
        std::cerr << "Aucun mot de passe reçu sur l'entrée standard.\n";
        return 2;
    }
    if (!school::mot_de_passe_acceptable(mdp)) {
        std::cerr << "Mot de passe refusé : 8 à 128 caractères attendus.\n";
        return 2;
    }
    std::cout << school::hacher_mot_de_passe(mdp) << '\n';
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        school::initialiser_crypto();

        if (argc > 1) {
            const std::string option = argv[1];
            if (option == "--help" || option == "-h") {
                afficher_aide();
                return 0;
            }
            if (option == "--hash-password") {
                return hacher_depuis_entree();
            }
            std::cerr << "Option inconnue : " << option << " (voir --help)\n";
            return 2;
        }

        const school::DbConfig config = school::charger_config([](const char* nom) { return std::getenv(nom); });

        school::Database db(config);  // la connexion est fermée automatiquement à la destruction
        std::cout << "Connexion à PostgreSQL réussie (base \"" << config.dbname << "\" sur " << config.host << ":"
                  << config.port << ").\n";

        school::Console console(std::cin, std::cout, entree_est_un_terminal());
        school::Application application(db, console);
        return application.Executer();
    } catch (const school::ErreurConfiguration& e) {
        std::cerr << "Configuration invalide : " << e.what() << '\n';
        return 2;
    } catch (const school::ErreurConnexion& e) {
        std::cerr << "Échec de la connexion à PostgreSQL : " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Erreur fatale : " << e.what() << '\n';
        return 1;
    }
}
