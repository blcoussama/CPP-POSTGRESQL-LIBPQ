#include "school/utilisateurs.hpp"

#include "validation.hpp"

#include <utility>

namespace school {

namespace {

// Insère un compte (parent, étudiant, enseignant ou admin) et traduit l'e-mail en double en erreur métier.
int inserer_compte(Database& db, const char* sql, const std::vector<Parametre>& parametres, TypeCompte type,
                   const std::string& email) {
    try {
        return db.executer(sql, parametres).entier(0, 0);
    } catch (const ErreurBaseDeDonnees& e) {
        if (e.violation_unicite()) {
            throw ErreurMetier("Un compte " + libelle(type) + " utilise déjà l'e-mail " + email + ".");
        }
        throw;
    }
}

}  // namespace

Admin::Admin(int id, std::string nom, std::string email, Database& db)
    : Utilisateur(id, std::move(nom), std::move(email)), db_(&db) {}

Admin Admin::Charger(Database& db, int admin_id) {
    Resultat res = db.executer("SELECT nom, email FROM admins WHERE admin_id = $1", {param(admin_id)});
    if (res.lignes() == 0) {
        throw ErreurMetier("Administrateur introuvable (ID " + std::to_string(admin_id) + ").");
    }
    return Admin(admin_id, res.texte(0, 0), res.texte(0, 1), db);
}

void Admin::Affichage(std::ostream& out) const {
    out << "ID Admin : " << GetUtilisateurId() << ", Nom : " << nom_ << ", Email : " << email_ << '\n';
}

// ---------------------------------------------------------------- Administrateurs

int Admin::Ajouter_Admin(const std::string& nom, const std::string& email, const std::string& mdp) {
    const std::string nom_ok = detail::exiger_nom(nom);
    const std::string email_ok = detail::exiger_email(email);
    const std::string empreinte = detail::exiger_empreinte(mdp);
    return inserer_compte(*db_, "INSERT INTO admins (nom, email, mdp_hash) VALUES ($1, $2, $3) RETURNING admin_id",
                          {param(nom_ok), param(email_ok), param(empreinte)}, TypeCompte::Admin, email_ok);
}

void Admin::Supprimer_Admin(int admin_id) {
    if (admin_id == GetUtilisateurId()) {
        throw ErreurMetier("Vous ne pouvez pas supprimer votre propre compte administrateur.");
    }
    Resultat res = db_->executer("DELETE FROM admins WHERE admin_id = $1", {param(admin_id)});
    if (res.lignes_affectees() == 0) {
        throw ErreurMetier("Administrateur introuvable (ID " + std::to_string(admin_id) + ").");
    }
}

// ---------------------------------------------------------------- Classes et matières

Classe Admin::Creer_Classe(const std::string& nom) {
    const std::string nom_ok = detail::exiger_nom(nom);
    try {
        Resultat res = db_->executer("INSERT INTO classes (nom) VALUES ($1) RETURNING classe_id", {param(nom_ok)});
        return Classe(res.entier(0, 0), nom_ok);
    } catch (const ErreurBaseDeDonnees& e) {
        if (e.violation_unicite()) {
            throw ErreurMetier("La classe \"" + nom_ok + "\" existe déjà.");
        }
        throw;
    }
}

Matiere Admin::Creer_Matiere(const std::string& nom) {
    const std::string nom_ok = detail::exiger_nom(nom);
    try {
        Resultat res = db_->executer("INSERT INTO matieres (nom) VALUES ($1) RETURNING matiere_id", {param(nom_ok)});
        return Matiere(res.entier(0, 0), nom_ok);
    } catch (const ErreurBaseDeDonnees& e) {
        if (e.violation_unicite()) {
            throw ErreurMetier("La matière \"" + nom_ok + "\" existe déjà.");
        }
        throw;
    }
}

// ---------------------------------------------------------------- Comptes

Parent Admin::Creer_Parent(const std::string& nom, const std::string& email, const std::string& mdp) {
    const std::string nom_ok = detail::exiger_nom(nom);
    const std::string email_ok = detail::exiger_email(email);
    const std::string empreinte = detail::exiger_empreinte(mdp);
    const int id = inserer_compte(*db_,
                                  "INSERT INTO parents (nom, email, mdp_hash) VALUES ($1, $2, $3) RETURNING parent_id",
                                  {param(nom_ok), param(email_ok), param(empreinte)}, TypeCompte::Parent, email_ok);
    return Parent(id, nom_ok, email_ok, *db_);
}

Etudiant Admin::Creer_Etudiant(const std::string& nom, const std::string& email, const std::string& mdp,
                               const Date& date_naissance) {
    const std::string nom_ok = detail::exiger_nom(nom);
    const std::string email_ok = detail::exiger_email(email);
    detail::exiger_date(date_naissance, "Date de naissance");
    if (!(date_naissance < aujourd_hui())) {
        throw ErreurMetier("La date de naissance doit être dans le passé.");
    }
    const std::string empreinte = detail::exiger_empreinte(mdp);
    const int id = inserer_compte(
        *db_,
        "INSERT INTO etudiants (nom, email, mdp_hash, date_naissance) VALUES ($1, $2, $3, $4::date) "
        "RETURNING etudiant_id",
        {param(nom_ok), param(email_ok), param(empreinte), param(to_sql(date_naissance))}, TypeCompte::Etudiant,
        email_ok);
    return Etudiant(id, nom_ok, email_ok, date_naissance, std::nullopt, {}, *db_);
}

Enseignant Admin::Creer_Enseignant(const std::string& nom, const std::string& email, const std::string& mdp) {
    const std::string nom_ok = detail::exiger_nom(nom);
    const std::string email_ok = detail::exiger_email(email);
    const std::string empreinte = detail::exiger_empreinte(mdp);
    const int id = inserer_compte(
        *db_, "INSERT INTO enseignants (nom, email, mdp_hash) VALUES ($1, $2, $3) RETURNING enseignant_id",
        {param(nom_ok), param(email_ok), param(empreinte)}, TypeCompte::Enseignant, email_ok);
    return Enseignant(id, nom_ok, email_ok, std::nullopt, {}, *db_);
}

// ---------------------------------------------------------------- Assignations

void Admin::Assigner_Parent_a_Etudiant(int etudiant_id, int parent_id) {
    detail::exiger_existence(*db_, "SELECT 1 FROM parents WHERE parent_id = $1", parent_id, "Parent introuvable");
    Resultat res = db_->executer("UPDATE etudiants SET parent_id = $1 WHERE etudiant_id = $2",
                                 {param(parent_id), param(etudiant_id)});
    if (res.lignes_affectees() == 0) {
        throw ErreurMetier("Étudiant introuvable (ID " + std::to_string(etudiant_id) + ").");
    }
}

bool Admin::Assigner_Etudiant_a_Classe(int etudiant_id, int classe_id) {
    detail::exiger_existence(*db_, "SELECT 1 FROM etudiants WHERE etudiant_id = $1", etudiant_id,
                             "Étudiant introuvable");
    detail::exiger_existence(*db_, "SELECT 1 FROM classes WHERE classe_id = $1", classe_id, "Classe introuvable");
    Resultat res = db_->executer(
        "INSERT INTO etudiants_classes (etudiant_id, classe_id) VALUES ($1, $2) ON CONFLICT DO NOTHING",
        {param(etudiant_id), param(classe_id)});
    return res.lignes_affectees() == 1;
}

bool Admin::Assigner_Matiere_a_Enseignant(int enseignant_id, int matiere_id) {
    detail::exiger_existence(*db_, "SELECT 1 FROM matieres WHERE matiere_id = $1", matiere_id, "Matière introuvable");
    Resultat actuelle =
        db_->executer("SELECT matiere_id FROM enseignants WHERE enseignant_id = $1", {param(enseignant_id)});
    if (actuelle.lignes() == 0) {
        throw ErreurMetier("Enseignant introuvable (ID " + std::to_string(enseignant_id) + ").");
    }
    if (actuelle.entier_optionnel(0, 0) == matiere_id) {
        return false;  // l'enseignant enseigne déjà cette matière
    }
    db_->executer("UPDATE enseignants SET matiere_id = $1 WHERE enseignant_id = $2",
                  {param(matiere_id), param(enseignant_id)});
    return true;
}

bool Admin::Assigner_Enseignant_a_Classe(int enseignant_id, int classe_id) {
    detail::exiger_existence(*db_, "SELECT 1 FROM enseignants WHERE enseignant_id = $1", enseignant_id,
                             "Enseignant introuvable");
    detail::exiger_existence(*db_, "SELECT 1 FROM classes WHERE classe_id = $1", classe_id, "Classe introuvable");
    Resultat res = db_->executer(
        "INSERT INTO enseignants_classes (enseignant_id, classe_id) VALUES ($1, $2) ON CONFLICT DO NOTHING",
        {param(enseignant_id), param(classe_id)});
    return res.lignes_affectees() == 1;
}

// ---------------------------------------------------------------- Récupération

Matiere Admin::Recuperer_Matiere(const std::string& nom) {
    Resultat res = db_->executer("SELECT matiere_id, nom FROM matieres WHERE nom = $1", {param(trim(nom))});
    if (res.lignes() == 0) {
        throw ErreurMetier("Matière introuvable : \"" + trim(nom) + "\".");
    }
    return Matiere(res.entier(0, 0), res.texte(0, 1));
}

Matiere Admin::Recuperer_Matiere_par_ID(int matiere_id) {
    Resultat res = db_->executer("SELECT nom FROM matieres WHERE matiere_id = $1", {param(matiere_id)});
    if (res.lignes() == 0) {
        throw ErreurMetier("Matière introuvable (ID " + std::to_string(matiere_id) + ").");
    }
    return Matiere(matiere_id, res.texte(0, 0));
}

Enseignant Admin::Recuperer_Enseignant_par_ID(int enseignant_id) {
    return Enseignant::Charger(*db_, enseignant_id);
}

Parent Admin::Recuperer_Parent_par_ID(int parent_id) {
    return Parent::Charger(*db_, parent_id);
}

Etudiant Admin::Recuperer_Etudiant_par_ID(int etudiant_id) {
    return Etudiant::Charger(*db_, etudiant_id);
}

std::vector<Classe> Admin::Recuperer_Classes_Etudiant(int etudiant_id) {
    return Etudiant::Charger(*db_, etudiant_id).GetClasses();
}

// ---------------------------------------------------------------- Moyennes

MoyennesClasse Admin::Calculer_Moyennes_Etudiants(int classe_id) {
    Resultat classe = db_->executer("SELECT nom FROM classes WHERE classe_id = $1", {param(classe_id)});
    if (classe.lignes() == 0) {
        throw ErreurMetier("Classe introuvable (ID " + std::to_string(classe_id) + ").");
    }
    MoyennesClasse moyennes;
    moyennes.classe_id = classe_id;
    moyennes.nom_classe = classe.texte(0, 0);

    // Seules les notes des examens passés par cette classe comptent dans la moyenne de la classe.
    Resultat res = db_->executer(R"(
        SELECT e.etudiant_id, e.nom, COUNT(n.note_id), ROUND(AVG(n.note_val), 2)
        FROM etudiants_classes ec
        JOIN etudiants e ON e.etudiant_id = ec.etudiant_id
        LEFT JOIN (notes n JOIN examens_classes exc ON exc.examen_id = n.examen_id AND exc.classe_id = $1)
               ON n.etudiant_id = e.etudiant_id
        WHERE ec.classe_id = $1
        GROUP BY e.etudiant_id, e.nom
        ORDER BY e.nom, e.etudiant_id)",
                                 {param(classe_id)});
    for (int i = 0; i < res.lignes(); ++i) {
        MoyenneEtudiant ligne;
        ligne.etudiant_id = res.entier(i, 0);
        ligne.nom = res.texte(i, 1);
        ligne.nombre_notes = res.entier(i, 2);
        if (!res.est_null(i, 3)) {
            ligne.moyenne = res.texte(i, 3);
        }
        moyennes.etudiants.push_back(std::move(ligne));
    }
    return moyennes;
}

// ---------------------------------------------------------------- Listes

std::vector<Classe> Admin::Lister_Classes() const {
    Resultat res = db_->executer("SELECT classe_id, nom FROM classes ORDER BY classe_id");
    std::vector<Classe> classes;
    for (int i = 0; i < res.lignes(); ++i) {
        classes.emplace_back(res.entier(i, 0), res.texte(i, 1));
    }
    return classes;
}

std::vector<Matiere> Admin::Lister_Matieres() const {
    Resultat res = db_->executer("SELECT matiere_id, nom FROM matieres ORDER BY matiere_id");
    std::vector<Matiere> matieres;
    for (int i = 0; i < res.lignes(); ++i) {
        matieres.emplace_back(res.entier(i, 0), res.texte(i, 1));
    }
    return matieres;
}

std::vector<CompteResume> Admin::Lister_Comptes(TypeCompte type) const {
    // Requêtes constantes choisies selon le type : aucune donnée saisie n'entre dans le SQL.
    const char* sql = nullptr;
    switch (type) {
        case TypeCompte::Admin:
            sql = "SELECT admin_id, nom, email, '' FROM admins ORDER BY admin_id";
            break;
        case TypeCompte::Enseignant:
            sql = "SELECT e.enseignant_id, e.nom, e.email, "
                  "'matière : ' || COALESCE(m.nom, 'aucune') || ' | classes : ' || "
                  "COALESCE((SELECT string_agg(c.nom, ', ' ORDER BY c.nom) FROM enseignants_classes ec "
                  "JOIN classes c ON c.classe_id = ec.classe_id WHERE ec.enseignant_id = e.enseignant_id), 'aucune') "
                  "FROM enseignants e LEFT JOIN matieres m ON m.matiere_id = e.matiere_id ORDER BY e.enseignant_id";
            break;
        case TypeCompte::Parent:
            sql = "SELECT p.parent_id, p.nom, p.email, "
                  "(SELECT COUNT(*) FROM etudiants et WHERE et.parent_id = p.parent_id) || ' enfant(s)' "
                  "FROM parents p ORDER BY p.parent_id";
            break;
        case TypeCompte::Etudiant:
            sql = "SELECT e.etudiant_id, e.nom, e.email, "
                  "'parent : ' || COALESCE(p.nom, 'aucun') || ' | classes : ' || "
                  "COALESCE((SELECT string_agg(c.nom, ', ' ORDER BY c.nom) FROM etudiants_classes ec "
                  "JOIN classes c ON c.classe_id = ec.classe_id WHERE ec.etudiant_id = e.etudiant_id), 'aucune') "
                  "FROM etudiants e LEFT JOIN parents p ON p.parent_id = e.parent_id ORDER BY e.etudiant_id";
            break;
    }
    Resultat res = db_->executer(sql);
    std::vector<CompteResume> comptes;
    for (int i = 0; i < res.lignes(); ++i) {
        comptes.push_back({res.entier(i, 0), res.texte(i, 1), res.texte(i, 2), res.texte(i, 3)});
    }
    return comptes;
}

}  // namespace school
