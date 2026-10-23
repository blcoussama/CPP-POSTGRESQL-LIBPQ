#include "school/menu.hpp"

#include "school/mot_de_passe.hpp"
#include "school/saisie.hpp"

namespace school {

Application::Application(Database& db, Console& console) : db_(db), console_(console) {}

template <typename Action>
void Application::Proteger(Action&& action) {
    try {
        action();
    } catch (const ErreurMetier& e) {
        console_.out() << "Erreur : " << e.what() << '\n';
    } catch (const ErreurBaseDeDonnees& e) {
        console_.out() << "Erreur PostgreSQL : " << e.what() << '\n';
    } catch (const ErreurCrypto& e) {
        console_.out() << "Erreur : " << e.what() << '\n';
    }
}

std::string Application::Lire_Nouveau_Mot_De_Passe() {
    const std::string mdp = console_.lire_secret("Mot de passe (8 caractères minimum) : ");
    const std::string confirmation = console_.lire_secret("Confirmez le mot de passe : ");
    if (mdp != confirmation) {
        throw ErreurMetier("Les deux mots de passe ne correspondent pas.");
    }
    if (!mot_de_passe_acceptable(mdp)) {
        throw ErreurMetier("Mot de passe refusé : 8 à 128 caractères attendus.");
    }
    return mdp;
}

int Application::Executer() {
    std::ostream& out = console_.out();
    try {
        for (;;) {
            out << "\n===== Gestion scolaire (C++ / PostgreSQL) =====\n"
                << "1. Espace administrateur\n"
                << "2. Espace enseignant\n"
                << "3. Espace parent\n"
                << "4. Espace étudiant\n"
                << "5. Créer le premier administrateur\n"
                << "0. Quitter\n";
            const int choix = console_.lire_choix("Votre choix : ", 0, 5);
            switch (choix) {
                case 0:
                    out << "Au revoir.\n";
                    return 0;
                case 1:
                    if (auto id = Connexion(TypeCompte::Admin)) Proteger([&] { Menu_Admin(*id); });
                    break;
                case 2:
                    if (auto id = Connexion(TypeCompte::Enseignant)) Proteger([&] { Menu_Enseignant(*id); });
                    break;
                case 3:
                    if (auto id = Connexion(TypeCompte::Parent)) Proteger([&] { Menu_Parent(*id); });
                    break;
                case 4:
                    if (auto id = Connexion(TypeCompte::Etudiant)) Proteger([&] { Menu_Etudiant(*id); });
                    break;
                case 5:
                    Proteger([&] { Initialiser_Premier_Admin(); });
                    break;
                default:
                    break;
            }
        }
    } catch (const FinDeSaisie&) {
        out << "Fin de la saisie : arrêt du programme.\n";
        return 0;
    }
}

std::optional<int> Application::Connexion(TypeCompte type) {
    std::ostream& out = console_.out();
    out << "\n--- Connexion " << libelle(type) << " ---\n";
    const std::string email = console_.lire_ligne("Email : ");
    const std::string mdp = console_.lire_secret("Mot de passe : ");
    std::optional<int> id;
    Proteger([&] { id = Authentifier(db_, type, email, mdp); });
    if (!id) {
        out << "Identifiants incorrects.\n";
    }
    return id;
}

void Application::Initialiser_Premier_Admin() {
    std::ostream& out = console_.out();
    if (Existe_Admin(db_)) {
        out << "Un administrateur existe déjà : utilisez l'espace administrateur.\n";
        return;
    }
    const std::string nom = console_.lire_ligne("Nom : ");
    const std::string email = console_.lire_ligne("Email : ");
    const std::string mdp = Lire_Nouveau_Mot_De_Passe();
    const int id = Creer_Premier_Admin(db_, nom, email, mdp);
    out << "Administrateur créé avec l'ID " << id << ".\n";
}

// ---------------------------------------------------------------- ADMINISTRATEUR

void Application::Menu_Admin(int admin_id) {
    std::ostream& out = console_.out();
    Admin admin = Admin::Charger(db_, admin_id);
    out << "Bienvenue, " << admin.GetNom() << ".\n";

    for (;;) {
        out << "\n--- Espace administrateur ---\n"
            << " 1. Lister les classes et les matières\n"
            << " 2. Lister les comptes\n"
            << " 3. Créer une classe\n"
            << " 4. Créer une matière\n"
            << " 5. Créer un parent\n"
            << " 6. Créer un étudiant\n"
            << " 7. Créer un enseignant\n"
            << " 8. Ajouter un administrateur\n"
            << " 9. Assigner un parent à un étudiant\n"
            << "10. Assigner un étudiant à une classe\n"
            << "11. Assigner une matière à un enseignant\n"
            << "12. Assigner un enseignant à une classe\n"
            << "13. Afficher la fiche d'un étudiant\n"
            << "14. Calculer les moyennes d'une classe\n"
            << "15. Supprimer un administrateur\n"
            << " 0. Se déconnecter\n";
        const int choix = console_.lire_choix("Votre choix : ", 0, 15);
        if (choix == 0) {
            out << "Déconnexion.\n";
            return;
        }
        Proteger([&] {
            switch (choix) {
                case 1: {
                    out << "--- Classes ---\n";
                    for (const auto& c : admin.Lister_Classes()) c.Affichage(out);
                    out << "--- Matières ---\n";
                    for (const auto& m : admin.Lister_Matieres()) m.Affichage(out);
                    break;
                }
                case 2: {
                    for (TypeCompte type : {TypeCompte::Admin, TypeCompte::Enseignant, TypeCompte::Parent,
                                            TypeCompte::Etudiant}) {
                        out << "--- Comptes " << libelle(type) << " ---\n";
                        for (const auto& compte : admin.Lister_Comptes(type)) {
                            out << "[" << compte.id << "] " << compte.nom << " <" << compte.email << ">";
                            if (!compte.complement.empty()) out << " - " << compte.complement;
                            out << '\n';
                        }
                    }
                    break;
                }
                case 3: {
                    Classe classe = admin.Creer_Classe(console_.lire_ligne("Nom de la classe : "));
                    out << "Classe \"" << classe.GetNom() << "\" créée avec l'ID " << classe.GetClasseId() << ".\n";
                    break;
                }
                case 4: {
                    Matiere matiere = admin.Creer_Matiere(console_.lire_ligne("Nom de la matière : "));
                    out << "Matière \"" << matiere.GetNom() << "\" créée avec l'ID " << matiere.GetMatiereId()
                        << ".\n";
                    break;
                }
                case 5: {
                    const std::string nom = console_.lire_ligne("Nom du parent : ");
                    const std::string email = console_.lire_ligne("Email : ");
                    Parent parent = admin.Creer_Parent(nom, email, Lire_Nouveau_Mot_De_Passe());
                    out << "Parent \"" << parent.GetNom() << "\" créé avec l'ID " << parent.GetParentId() << ".\n";
                    break;
                }
                case 6: {
                    const std::string nom = console_.lire_ligne("Nom de l'étudiant : ");
                    const std::string email = console_.lire_ligne("Email : ");
                    const std::string mdp = Lire_Nouveau_Mot_De_Passe();
                    const Date naissance = console_.lire_date("Date de naissance (JJ/MM/AAAA) : ");
                    Etudiant etudiant = admin.Creer_Etudiant(nom, email, mdp, naissance);
                    out << "Étudiant \"" << etudiant.GetNom() << "\" créé avec l'ID " << etudiant.GetUtilisateurId()
                        << ".\n";
                    break;
                }
                case 7: {
                    const std::string nom = console_.lire_ligne("Nom de l'enseignant : ");
                    const std::string email = console_.lire_ligne("Email : ");
                    Enseignant enseignant = admin.Creer_Enseignant(nom, email, Lire_Nouveau_Mot_De_Passe());
                    out << "Enseignant \"" << enseignant.GetNom() << "\" créé avec l'ID "
                        << enseignant.GetUtilisateurId() << ".\n";
                    break;
                }
                case 8: {
                    const std::string nom = console_.lire_ligne("Nom de l'administrateur : ");
                    const std::string email = console_.lire_ligne("Email : ");
                    const int id = admin.Ajouter_Admin(nom, email, Lire_Nouveau_Mot_De_Passe());
                    out << "Administrateur ajouté avec l'ID " << id << ".\n";
                    break;
                }
                case 9: {
                    const int etudiant_id = console_.lire_id("ID de l'étudiant : ");
                    const int parent_id = console_.lire_id("ID du parent : ");
                    admin.Assigner_Parent_a_Etudiant(etudiant_id, parent_id);
                    out << "Parent assigné à l'étudiant.\n";
                    break;
                }
                case 10: {
                    const int etudiant_id = console_.lire_id("ID de l'étudiant : ");
                    const int classe_id = console_.lire_id("ID de la classe : ");
                    out << (admin.Assigner_Etudiant_a_Classe(etudiant_id, classe_id)
                                ? "Étudiant assigné à la classe.\n"
                                : "L'étudiant est déjà dans cette classe.\n");
                    break;
                }
                case 11: {
                    const int enseignant_id = console_.lire_id("ID de l'enseignant : ");
                    const int matiere_id = console_.lire_id("ID de la matière : ");
                    out << (admin.Assigner_Matiere_a_Enseignant(enseignant_id, matiere_id)
                                ? "Matière assignée à l'enseignant.\n"
                                : "L'enseignant enseigne déjà cette matière.\n");
                    break;
                }
                case 12: {
                    const int enseignant_id = console_.lire_id("ID de l'enseignant : ");
                    const int classe_id = console_.lire_id("ID de la classe : ");
                    out << (admin.Assigner_Enseignant_a_Classe(enseignant_id, classe_id)
                                ? "Enseignant assigné à la classe.\n"
                                : "L'enseignant est déjà assigné à cette classe.\n");
                    break;
                }
                case 13: {
                    const int etudiant_id = console_.lire_id("ID de l'étudiant : ");
                    admin.Recuperer_Etudiant_par_ID(etudiant_id).Afficher_Informations_Etudiant(out);
                    break;
                }
                case 14: {
                    const MoyennesClasse moyennes =
                        admin.Calculer_Moyennes_Etudiants(console_.lire_id("ID de la classe : "));
                    out << "=== Moyennes de la classe " << moyennes.nom_classe << " ===\n";
                    if (moyennes.etudiants.empty()) out << "(aucun étudiant dans cette classe)\n";
                    for (const auto& e : moyennes.etudiants) {
                        out << e.nom << " : "
                            << (e.moyenne ? *e.moyenne + "/20 (" + std::to_string(e.nombre_notes) + " note(s))"
                                          : std::string("pas de notes"))
                            << '\n';
                    }
                    break;
                }
                case 15: {
                    const int id = console_.lire_id("ID de l'administrateur à supprimer : ");
                    if (console_.confirmer("Confirmer la suppression (o/N) : ")) {
                        admin.Supprimer_Admin(id);
                        out << "Administrateur supprimé.\n";
                    } else {
                        out << "Suppression annulée.\n";
                    }
                    break;
                }
                default:
                    break;
            }
        });
    }
}

// ---------------------------------------------------------------- ENSEIGNANT

void Application::Menu_Enseignant(int enseignant_id) {
    std::ostream& out = console_.out();
    out << "Bienvenue, " << Enseignant::Charger(db_, enseignant_id).GetNom() << ".\n";

    for (;;) {
        out << "\n--- Espace enseignant ---\n"
            << "1. Mes informations (matière, classes et étudiants)\n"
            << "2. Mes examens\n"
            << "3. Créer un examen pour une de mes classes\n"
            << "4. Ajouter une note\n"
            << "0. Se déconnecter\n";
        const int choix = console_.lire_choix("Votre choix : ", 0, 4);
        if (choix == 0) {
            out << "Déconnexion.\n";
            return;
        }
        Proteger([&] {
            // Rechargé à chaque action : l'administrateur peut modifier les assignations entre-temps.
            Enseignant enseignant = Enseignant::Charger(db_, enseignant_id);
            switch (choix) {
                case 1:
                    enseignant.Affichage(out);
                    for (const auto& classe : enseignant.GetClasses()) {
                        out << "Étudiants de " << classe.GetNom() << " :\n";
                        for (const auto& e : enseignant.Etudiants_De_La_Classe(classe.GetClasseId())) {
                            out << "  [" << e.etudiant_id << "] " << e.nom << '\n';
                        }
                    }
                    break;
                case 2: {
                    const auto examens = enseignant.Mes_Examens();
                    if (examens.empty()) out << "(aucun examen)\n";
                    for (const auto& examen : examens) {
                        examen.Affichage(out);
                        out << "--\n";
                    }
                    break;
                }
                case 3: {
                    const int classe_id = console_.lire_id("ID de la classe : ");
                    const std::string titre = console_.lire_ligne("Titre : ");
                    const std::string description = console_.lire_ligne("Description : ");
                    const Date date = console_.lire_date("Date de l'examen (JJ/MM/AAAA) : ");
                    Examen examen = enseignant.Creer_Examen(titre, description, date, classe_id);
                    out << "[SUCCÈS] Examen créé avec l'ID " << examen.GetExamenId() << " : \"" << examen.GetTitre()
                        << "\"\n"
                        << "-> Matière : " << examen.GetMatieres().front().GetNom() << '\n'
                        << "-> Classe : " << examen.GetClasses().front().GetNom() << '\n'
                        << "-> Date : " << to_fr(examen.GetDate()) << '\n';
                    break;
                }
                case 4: {
                    const int examen_id = console_.lire_id("ID de l'examen : ");
                    const int etudiant_id = console_.lire_id("ID de l'étudiant : ");
                    const double valeur = console_.lire_note("Note (/20) : ");
                    Note note = enseignant.Ajouter_Note(etudiant_id, examen_id, valeur);
                    out << "Note ajoutée : ";
                    note.Affichage(out);
                    break;
                }
                default:
                    break;
            }
        });
    }
}

// ---------------------------------------------------------------- PARENT

void Application::Menu_Parent(int parent_id) {
    std::ostream& out = console_.out();
    Parent parent = Parent::Charger(db_, parent_id);
    out << "Bienvenue, " << parent.GetNom() << ".\n";

    for (;;) {
        out << "\n--- Espace parent ---\n"
            << "1. Voir les résultats de mes enfants\n"
            << "0. Se déconnecter\n";
        if (console_.lire_choix("Votre choix : ", 0, 1) == 0) {
            out << "Déconnexion.\n";
            return;
        }
        Proteger([&] {
            const auto resultats = parent.Voir_Resultats_Enfants();
            if (resultats.empty()) {
                out << "Aucun résultat trouvé pour vos enfants.\n";
                return;
            }
            out << "Résultats de vos enfants :\n";
            for (const auto& r : resultats) {
                out << "Enfant : " << r.enfant << ", Examen : " << r.examen << ", Matière : " << r.matiere
                    << ", Note : " << r.note << "/20\n";
            }
        });
    }
}

// ---------------------------------------------------------------- ETUDIANT

void Application::Menu_Etudiant(int etudiant_id) {
    std::ostream& out = console_.out();
    out << "Bienvenue, " << Etudiant::Charger(db_, etudiant_id).GetNom() << ".\n";

    for (;;) {
        out << "\n--- Espace étudiant ---\n"
            << "1. Mes informations, notes et moyenne\n"
            << "0. Se déconnecter\n";
        if (console_.lire_choix("Votre choix : ", 0, 1) == 0) {
            out << "Déconnexion.\n";
            return;
        }
        Proteger([&] { Etudiant::Charger(db_, etudiant_id).Afficher_Informations_Etudiant(out); });
    }
}

}  // namespace school
