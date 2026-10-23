// Tests d'intégration des classes métier contre un vrai serveur PostgreSQL.
//
// Connexion : variables PG_DB_HOST, PG_DB_PORT, PG_DB_NAME, PG_DB_USER, PG_DB_PASSWORD.
// Chaque test travaille dans un schéma temporaire (it_<aléatoire>) supprimé à la fin :
// les tables existantes de la base ne sont jamais modifiées.
// Sans configuration, les tests sont ignorés (SKIPPED), sauf si SCHOOL_REQUIRE_DB=1 (CI) : ils échouent alors.

#include "school/config.hpp"
#include "school/database.hpp"
#include "school/mot_de_passe.hpp"
#include "school/utilisateurs.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <random>
#include <sstream>
#include <string>

using namespace school;

namespace {

std::string lire_fichier(const std::string& chemin) {
    std::ifstream fichier(chemin);
    if (!fichier) {
        throw std::runtime_error("Fichier introuvable : " + chemin);
    }
    std::stringstream contenu;
    contenu << fichier.rdbuf();
    return contenu.str();
}

// Les scripts SQL du dépôt (fichiers de confiance) contiennent plusieurs instructions :
// ils sont exécutés avec PQexec, réservé à ce code de test. Le programme n'utilise que PQexecParams.
void executer_script(Database& db, const std::string& chemin) {
    PGresult* res = PQexec(db.connexion(), lire_fichier(chemin).c_str());
    const ExecStatusType statut = PQresultStatus(res);
    const std::string erreur = PQresultErrorMessage(res);
    PQclear(res);
    if (statut != PGRES_COMMAND_OK && statut != PGRES_TUPLES_OK) {
        throw std::runtime_error("Échec du script " + chemin + " : " + erreur);
    }
}

const std::string kSqlDir = SCHOOL_SQL_DIR;
const std::string kMdp = "Secret2026!";

class Scolarite : public ::testing::Test {
protected:
    static void SetUpTestSuite() { initialiser_crypto(); }

    void SetUp() override {
        DbConfig config;
        try {
            config = charger_config([](const char* nom) { return std::getenv(nom); });
        } catch (const ErreurConfiguration& e) {
            const char* exige = std::getenv("SCHOOL_REQUIRE_DB");
            if (exige != nullptr && std::string(exige) == "1") {
                FAIL() << "Base de test obligatoire : " << e.what();
            }
            GTEST_SKIP() << "PostgreSQL non configuré (" << e.what() << ")";
        }
        db_ = std::make_unique<Database>(config);

        std::mt19937 alea(std::random_device{}());
        schema_ = "it_" + std::to_string(alea() % 100000000u);
        // Nom de schéma généré ici (chiffres uniquement), jamais issu d'une saisie.
        db_->executer("CREATE SCHEMA " + schema_);
        db_->executer("SELECT set_config('search_path', $1, false)", {param(schema_)});
        executer_script(*db_, kSqlDir + "/schema.sql");
        admin_id_ = Creer_Premier_Admin(*db_, "Admin Test", "admin@test.example", kMdp);
    }

    void TearDown() override {
        if (db_ && !schema_.empty()) {
            db_->executer("SELECT set_config('search_path', 'public', false)");
            db_->executer("DROP SCHEMA " + schema_ + " CASCADE");
        }
    }

    Admin admin() { return Admin::Charger(*db_, admin_id_); }

    int compter(const std::string& sql, const std::vector<Parametre>& p = {}) {
        return db_->executer(sql, p).entier(0, 0);
    }

    std::unique_ptr<Database> db_;
    std::string schema_;
    int admin_id_ = 0;
};

// Jeu de données commun : 2 classes, 2 matières, 2 enseignants, 2 parents, 3 étudiants.
struct Ecole {
    Classe c1, c2;
    Matiere poo, java;
    int prof_poo, prof_java, parent_a, parent_b, lucas, emma, ines;
};

Ecole construire_ecole(Admin& a) {
    Classe c1 = a.Creer_Classe("3IIR G3");
    Classe c2 = a.Creer_Classe("4IIR G4");
    Matiere poo = a.Creer_Matiere("Programmation Orientée Objet");
    Matiere java = a.Creer_Matiere("Programmation Java");
    const int prof_poo = a.Creer_Enseignant("Claire MARTIN", "claire.martin@test.example", kMdp).GetUtilisateurId();
    const int prof_java = a.Creer_Enseignant("Paul BERNARD", "paul.bernard@test.example", kMdp).GetUtilisateurId();
    a.Assigner_Matiere_a_Enseignant(prof_poo, poo.GetMatiereId());
    a.Assigner_Matiere_a_Enseignant(prof_java, java.GetMatiereId());
    a.Assigner_Enseignant_a_Classe(prof_poo, c1.GetClasseId());
    a.Assigner_Enseignant_a_Classe(prof_java, c2.GetClasseId());
    const int parent_a = a.Creer_Parent("Jean DUPONT", "jean.dupont@test.example", kMdp).GetParentId();
    const int parent_b = a.Creer_Parent("Marie DUPONT", "marie.dupont@test.example", kMdp).GetParentId();
    const int lucas = a.Creer_Etudiant("Lucas DUPONT", "lucas@test.example", kMdp, Date{12, 9, 2010}).GetUtilisateurId();
    const int emma = a.Creer_Etudiant("Emma DUPONT", "emma@test.example", kMdp, Date{25, 6, 2011}).GetUtilisateurId();
    const int ines = a.Creer_Etudiant("Inès LEROY", "ines@test.example", kMdp, Date{3, 2, 2010}).GetUtilisateurId();
    a.Assigner_Parent_a_Etudiant(lucas, parent_a);
    a.Assigner_Parent_a_Etudiant(emma, parent_b);
    a.Assigner_Etudiant_a_Classe(lucas, c1.GetClasseId());
    a.Assigner_Etudiant_a_Classe(ines, c1.GetClasseId());
    a.Assigner_Etudiant_a_Classe(emma, c2.GetClasseId());
    return {c1, c2, poo, java, prof_poo, prof_java, parent_a, parent_b, lucas, emma, ines};
}

}  // namespace

// ---------------------------------------------------------------- Sécurité

TEST_F(Scolarite, InjectionSqlStockeeCommeTexte) {
    Admin a = admin();
    const std::string attaque = "x'); DROP TABLE notes; --";
    Classe classe = a.Creer_Classe(attaque);

    EXPECT_EQ(compter("SELECT COUNT(*) FROM classes WHERE nom = $1", {param(attaque)}), 1);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM pg_tables WHERE schemaname = $1 AND tablename = 'notes'",
                      {param(schema_)}),
              1);
    EXPECT_EQ(a.Lister_Classes().front().GetNom(), attaque);

    // Ancienne requête "WHERE nom = '" + nom + "'" : cette saisie renvoyait toutes les matières.
    a.Creer_Matiere("Programmation Java");
    EXPECT_THROW(a.Recuperer_Matiere("' OR '1'='1"), ErreurMetier);
}

TEST_F(Scolarite, MotDePasseHacheEtJamaisAffiche) {
    Admin a = admin();
    Parent parent = a.Creer_Parent("Jean DUPONT", "Jean.Dupont@Test.Example", kMdp);

    Resultat res = db_->executer("SELECT email, mdp_hash FROM parents WHERE parent_id = $1",
                                 {param(parent.GetParentId())});
    EXPECT_EQ(res.texte(0, 0), "jean.dupont@test.example");  // e-mail normalisé
    EXPECT_EQ(res.texte(0, 1).rfind("$argon2id$", 0), 0u);
    EXPECT_EQ(res.texte(0, 1).find(kMdp), std::string::npos);

    std::ostringstream sortie;
    parent.Affichage(sortie);
    a.Affichage(sortie);
    EXPECT_EQ(sortie.str().find(kMdp), std::string::npos);
    EXPECT_EQ(sortie.str().find("argon2"), std::string::npos);
}

TEST_F(Scolarite, MotDePasseEnClairRefuseParLeSchema) {
    try {
        db_->executer("INSERT INTO parents (nom, email, mdp_hash) VALUES ('X', 'x@test.example', 'motdepasse')");
        FAIL() << "La contrainte CHECK sur mdp_hash aurait dû refuser l'insertion.";
    } catch (const ErreurBaseDeDonnees& e) {
        EXPECT_TRUE(e.violation_contrainte_check()) << e.sqlstate();
    }
}

TEST_F(Scolarite, Authentification) {
    Admin a = admin();
    const int id = a.Creer_Enseignant("Claire MARTIN", "claire.martin@test.example", kMdp).GetUtilisateurId();

    EXPECT_EQ(Authentifier(*db_, TypeCompte::Enseignant, "claire.martin@test.example", kMdp), id);
    EXPECT_EQ(Authentifier(*db_, TypeCompte::Enseignant, " CLAIRE.MARTIN@test.example ", kMdp), id);
    EXPECT_FALSE(Authentifier(*db_, TypeCompte::Enseignant, "claire.martin@test.example", "mauvais-mdp"));
    EXPECT_FALSE(Authentifier(*db_, TypeCompte::Enseignant, "inconnu@test.example", kMdp));
    // Un compte enseignant ne donne pas accès à l'espace administrateur.
    EXPECT_FALSE(Authentifier(*db_, TypeCompte::Admin, "claire.martin@test.example", kMdp));
    EXPECT_FALSE(Authentifier(*db_, TypeCompte::Enseignant, "x' OR '1'='1", "x' OR '1'='1"));
}

TEST_F(Scolarite, MotDePasseTropCourtRefuse) {
    Admin a = admin();
    EXPECT_THROW(a.Creer_Parent("Jean DUPONT", "jean@test.example", "court"), ErreurMetier);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM parents"), 0);
}

// ---------------------------------------------------------------- Administrateurs

TEST_F(Scolarite, PremierAdministrateurUnique) {
    EXPECT_TRUE(Existe_Admin(*db_));
    EXPECT_THROW(Creer_Premier_Admin(*db_, "Autre", "autre@test.example", kMdp), ErreurMetier);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM admins"), 1);
}

TEST_F(Scolarite, SuppressionAdministrateur) {
    Admin a = admin();
    const int autre = a.Ajouter_Admin("Second Admin", "second@test.example", kMdp);
    EXPECT_THROW(a.Supprimer_Admin(a.GetUtilisateurId()), ErreurMetier);  // pas d'auto-suppression
    EXPECT_THROW(a.Supprimer_Admin(9999), ErreurMetier);
    a.Supprimer_Admin(autre);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM admins"), 1);
}

TEST_F(Scolarite, EmailEnDoubleRefuse) {
    Admin a = admin();
    a.Creer_Parent("Jean DUPONT", "jean@test.example", kMdp);
    EXPECT_THROW(a.Creer_Parent("Autre Parent", "JEAN@test.example", kMdp), ErreurMetier);
    a.Creer_Classe("4IIR G4");
    EXPECT_THROW(a.Creer_Classe("4IIR G4"), ErreurMetier);
    a.Creer_Matiere("Programmation Java");
    EXPECT_THROW(a.Creer_Matiere(" Programmation Java "), ErreurMetier);
}

// ---------------------------------------------------------------- Assignations

TEST_F(Scolarite, AssignationsIdempotentesEtIdInconnus) {
    Admin a = admin();
    Ecole e = construire_ecole(a);
    EXPECT_FALSE(a.Assigner_Etudiant_a_Classe(e.lucas, e.c1.GetClasseId()));       // déjà fait
    EXPECT_FALSE(a.Assigner_Enseignant_a_Classe(e.prof_poo, e.c1.GetClasseId()));
    EXPECT_FALSE(a.Assigner_Matiere_a_Enseignant(e.prof_poo, e.poo.GetMatiereId()));
    EXPECT_THROW(a.Assigner_Etudiant_a_Classe(9999, e.c1.GetClasseId()), ErreurMetier);
    EXPECT_THROW(a.Assigner_Etudiant_a_Classe(e.lucas, 9999), ErreurMetier);
    EXPECT_THROW(a.Assigner_Parent_a_Etudiant(e.lucas, 9999), ErreurMetier);
    EXPECT_THROW(a.Assigner_Parent_a_Etudiant(9999, e.parent_a), ErreurMetier);
    EXPECT_THROW(a.Assigner_Matiere_a_Enseignant(e.prof_poo, 9999), ErreurMetier);
}

TEST_F(Scolarite, EtudiantSansParentSeCharge) {
    // Régression : stoi() sur un parent_id NULL faisait planter Recuperer_Etudiant_par_ID.
    Admin a = admin();
    Ecole e = construire_ecole(a);
    Etudiant ines = a.Recuperer_Etudiant_par_ID(e.ines);
    EXPECT_FALSE(ines.GetParent().has_value());
    ASSERT_EQ(ines.GetClasses().size(), 1u);
    EXPECT_EQ(ines.GetClasses().front().GetNom(), "3IIR G3");
    EXPECT_EQ(ines.GetDateNaissance(), (Date{3, 2, 2010}));
    EXPECT_THROW(a.Recuperer_Etudiant_par_ID(9999), ErreurMetier);
}

// ---------------------------------------------------------------- Examens et notes

TEST_F(Scolarite, CreerExamenReglesEtTransaction) {
    Admin a = admin();
    Ecole e = construire_ecole(a);
    Enseignant poo = Enseignant::Charger(*db_, e.prof_poo);

    EXPECT_THROW(poo.Creer_Examen("Contrôle", "", Date{30, 1, 2025}, e.c2.GetClasseId()), ErreurMetier);
    EXPECT_THROW(poo.Creer_Examen("   ", "", Date{30, 1, 2025}, e.c1.GetClasseId()), ErreurMetier);

    // Enseignant sans matière : refus et aucune ligne partielle laissée en base.
    const int sans_matiere = a.Creer_Enseignant("Sans Matiere", "sans@test.example", kMdp).GetUtilisateurId();
    a.Assigner_Enseignant_a_Classe(sans_matiere, e.c1.GetClasseId());
    EXPECT_THROW(Enseignant::Charger(*db_, sans_matiere).Creer_Examen("T", "", Date{1, 2, 2025}, e.c1.GetClasseId()),
                 ErreurMetier);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM examens"), 0);

    Examen ex = poo.Creer_Examen("Contrôle de P.O.O", "Chapitre 5", Date{30, 1, 2025}, e.c1.GetClasseId());
    EXPECT_GT(ex.GetExamenId(), 0);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM examens_classes WHERE examen_id = $1", {param(ex.GetExamenId())}), 1);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM examens_matieres WHERE examen_id = $1 AND matiere_id = $2",
                      {param(ex.GetExamenId()), param(e.poo.GetMatiereId())}),
              1);
    ASSERT_EQ(poo.Mes_Examens().size(), 1u);
    EXPECT_EQ(poo.Mes_Examens().front().GetTitre(), "Contrôle de P.O.O");
}

TEST_F(Scolarite, AjouterNoteRegles) {
    Admin a = admin();
    Ecole e = construire_ecole(a);
    Enseignant poo = Enseignant::Charger(*db_, e.prof_poo);
    Enseignant java = Enseignant::Charger(*db_, e.prof_java);
    const int ex_poo = poo.Creer_Examen("Contrôle de P.O.O", "", Date{30, 1, 2025}, e.c1.GetClasseId()).GetExamenId();

    EXPECT_THROW(java.Ajouter_Note(e.lucas, ex_poo, 12), ErreurMetier);   // examen d'une autre matière
    EXPECT_THROW(poo.Ajouter_Note(e.emma, ex_poo, 12), ErreurMetier);     // étudiante hors de la classe
    EXPECT_THROW(poo.Ajouter_Note(e.lucas, ex_poo, 25), ErreurMetier);    // hors barème
    EXPECT_THROW(poo.Ajouter_Note(e.lucas, ex_poo, -1), ErreurMetier);
    EXPECT_THROW(poo.Ajouter_Note(e.lucas, 9999, 12), ErreurMetier);      // examen inexistant

    Note note = poo.Ajouter_Note(e.lucas, ex_poo, 15.5);
    EXPECT_GT(note.GetNoteId(), 0);
    EXPECT_THROW(poo.Ajouter_Note(e.lucas, ex_poo, 10), ErreurMetier);    // une seule note par examen
    EXPECT_EQ(compter("SELECT COUNT(*) FROM notes"), 1);
}

TEST_F(Scolarite, MoyennesParClasse) {
    Admin a = admin();
    Ecole e = construire_ecole(a);
    Enseignant poo = Enseignant::Charger(*db_, e.prof_poo);
    const int ex1 = poo.Creer_Examen("Contrôle 1", "", Date{30, 1, 2025}, e.c1.GetClasseId()).GetExamenId();
    const int ex2 = poo.Creer_Examen("Contrôle 2", "", Date{20, 2, 2025}, e.c1.GetClasseId()).GetExamenId();
    poo.Ajouter_Note(e.lucas, ex1, 15.5);
    poo.Ajouter_Note(e.lucas, ex2, 13);

    // Lucas suit aussi 4IIR G4 : sa note de Java ne doit pas entrer dans la moyenne de 3IIR G3.
    a.Assigner_Etudiant_a_Classe(e.lucas, e.c2.GetClasseId());
    Enseignant java = Enseignant::Charger(*db_, e.prof_java);
    const int ex_java = java.Creer_Examen("Contrôle de Java", "", Date{15, 2, 2025}, e.c2.GetClasseId()).GetExamenId();
    java.Ajouter_Note(e.lucas, ex_java, 4);

    MoyennesClasse m = a.Calculer_Moyennes_Etudiants(e.c1.GetClasseId());
    EXPECT_EQ(m.nom_classe, "3IIR G3");
    ASSERT_EQ(m.etudiants.size(), 2u);
    EXPECT_EQ(m.etudiants[0].nom, "Inès LEROY");
    EXPECT_FALSE(m.etudiants[0].moyenne.has_value());
    EXPECT_EQ(m.etudiants[1].nom, "Lucas DUPONT");
    EXPECT_EQ(m.etudiants[1].moyenne, std::optional<std::string>("14.25"));
    EXPECT_EQ(m.etudiants[1].nombre_notes, 2);

    // Moyenne générale de l'étudiant (toutes classes) : (15.5 + 13 + 4) / 3 = 10.83
    FicheEtudiant fiche = Etudiant::Charger(*db_, e.lucas).Informations();
    EXPECT_EQ(fiche.moyenne, std::optional<std::string>("10.83"));
    EXPECT_EQ(fiche.notes.size(), 3u);

    EXPECT_THROW(a.Calculer_Moyennes_Etudiants(9999), ErreurMetier);
}

TEST_F(Scolarite, ParentVoitSeulementSesEnfants) {
    Admin a = admin();
    Ecole e = construire_ecole(a);
    Enseignant poo = Enseignant::Charger(*db_, e.prof_poo);
    Enseignant java = Enseignant::Charger(*db_, e.prof_java);
    const int ex_poo = poo.Creer_Examen("Contrôle de P.O.O", "", Date{30, 1, 2025}, e.c1.GetClasseId()).GetExamenId();
    const int ex_java = java.Creer_Examen("Contrôle de Java", "", Date{15, 2, 2025}, e.c2.GetClasseId()).GetExamenId();
    poo.Ajouter_Note(e.lucas, ex_poo, 15.5);
    java.Ajouter_Note(e.emma, ex_java, 17);

    auto resultats = Parent::Charger(*db_, e.parent_a).Voir_Resultats_Enfants();
    ASSERT_EQ(resultats.size(), 1u);
    EXPECT_EQ(resultats[0].enfant, "Lucas DUPONT");
    EXPECT_EQ(resultats[0].matiere, "Programmation Orientée Objet");
    EXPECT_EQ(resultats[0].note, "15.50");

    auto resultats_b = Parent::Charger(*db_, e.parent_b).Voir_Resultats_Enfants();
    ASSERT_EQ(resultats_b.size(), 1u);
    EXPECT_EQ(resultats_b[0].enfant, "Emma DUPONT");
}

TEST_F(Scolarite, DonneesDeDemonstrationSeChargent) {
    // seed_demo.sql crée son propre administrateur : on repart d'un schéma vide.
    db_->executer("DELETE FROM admins");
    executer_script(*db_, kSqlDir + "/seed_demo.sql");
    EXPECT_EQ(compter("SELECT COUNT(*) FROM etudiants"), 3);
    EXPECT_EQ(compter("SELECT COUNT(*) FROM notes"), 2);
    EXPECT_TRUE(Authentifier(*db_, TypeCompte::Admin, "admin@ecole.example", "Demo2026!"));
    EXPECT_TRUE(Authentifier(*db_, TypeCompte::Parent, "jean.dupont@example.com", "Demo2026!"));
    EXPECT_FALSE(Authentifier(*db_, TypeCompte::Parent, "jean.dupont@example.com", "demo2026!"));
}

TEST_F(Scolarite, ErreurPostgresqlAvecSqlstate) {
    try {
        db_->executer("SELECT * FROM table_inexistante WHERE id = $1", {param(1)});
        FAIL() << "Une erreur était attendue.";
    } catch (const ErreurBaseDeDonnees& e) {
        EXPECT_EQ(e.sqlstate(), "42P01");  // undefined_table
    }
    // La connexion reste utilisable après une erreur.
    EXPECT_EQ(compter("SELECT 1 + $1::int", {param(1)}), 2);
}

// ---------------------------------------------------------------- Connexion

TEST(Connexion, EchecPropreSiServeurInjoignable) {
    DbConfig config;
    config.host = "127.0.0.1";
    config.port = "1";  // aucun serveur PostgreSQL n'écoute sur ce port
    config.dbname = "inexistante";
    config.user = "personne";
    EXPECT_THROW(Database db(config), ErreurConnexion);
}
