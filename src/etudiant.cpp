#include "school/utilisateurs.hpp"

#include <utility>

namespace school {

Etudiant::Etudiant(int id, std::string nom, std::string email, const Date& date_naissance,
                   std::optional<Parent> parent, std::vector<Classe> classes, Database& db)
    : Utilisateur(id, std::move(nom), std::move(email)),
      date_naissance_(date_naissance),
      parent_(std::move(parent)),
      classes_(std::move(classes)),
      db_(&db) {}

Etudiant Etudiant::Charger(Database& db, int etudiant_id) {
    Resultat res = db.executer(
        "SELECT nom, email, date_naissance, parent_id FROM etudiants WHERE etudiant_id = $1", {param(etudiant_id)});
    if (res.lignes() == 0) {
        throw ErreurMetier("Étudiant introuvable (ID " + std::to_string(etudiant_id) + ").");
    }
    const std::string nom = res.texte(0, 0);
    const std::string email = res.texte(0, 1);
    auto date = parse_date_sql(res.texte(0, 2));
    if (!date) {
        throw ErreurBaseDeDonnees("Date de naissance illisible : \"" + res.texte(0, 2) + "\".");
    }

    // Dans la version d'origine, stoi() sur un parent_id NULL faisait planter le programme.
    std::optional<Parent> parent;
    if (auto parent_id = res.entier_optionnel(0, 3)) {
        parent = Parent::Charger(db, *parent_id);
    }

    Resultat classes_res = db.executer(
        "SELECT c.classe_id, c.nom FROM classes c "
        "JOIN etudiants_classes ec ON ec.classe_id = c.classe_id "
        "WHERE ec.etudiant_id = $1 ORDER BY c.nom",
        {param(etudiant_id)});
    std::vector<Classe> classes;
    for (int i = 0; i < classes_res.lignes(); ++i) {
        classes.emplace_back(classes_res.entier(i, 0), classes_res.texte(i, 1));
    }
    return Etudiant(etudiant_id, nom, email, *date, std::move(parent), std::move(classes), db);
}

void Etudiant::Affichage(std::ostream& out) const {
    out << "ID Étudiant : " << GetUtilisateurId() << ", Nom : " << nom_ << ", Email : " << email_ << '\n'
        << "Date de naissance : " << to_fr(date_naissance_) << '\n';
    if (parent_) {
        parent_->Affichage(out);
    } else {
        out << "Parent : (aucun parent assigné)\n";
    }
}

FicheEtudiant Etudiant::Informations() const {
    FicheEtudiant fiche;
    const auto id = param(GetUtilisateurId());

    Resultat classes = db_->executer(
        "SELECT c.nom FROM classes c JOIN etudiants_classes ec ON ec.classe_id = c.classe_id "
        "WHERE ec.etudiant_id = $1 ORDER BY c.nom",
        {id});
    for (int i = 0; i < classes.lignes(); ++i) {
        fiche.classes.push_back(classes.texte(i, 0));
    }

    Resultat notes = db_->executer(
        "SELECT e.titre, m.nom, e.date_examen, n.note_val "
        "FROM notes n "
        "JOIN examens e ON e.examen_id = n.examen_id "
        "JOIN examens_matieres em ON em.examen_id = e.examen_id "
        "JOIN matieres m ON m.matiere_id = em.matiere_id "
        "WHERE n.etudiant_id = $1 "
        "ORDER BY e.date_examen, e.titre",
        {id});
    for (int i = 0; i < notes.lignes(); ++i) {
        fiche.notes.push_back(
            {notes.texte(i, 0), notes.texte(i, 1), parse_date_sql(notes.texte(i, 2)).value_or(Date{}), notes.texte(i, 3)});
    }

    // AVG renvoie NULL quand il n'y a aucune note : on ne confond plus « 0 de moyenne » et « pas de notes ».
    Resultat moyenne = db_->executer(
        "SELECT ROUND(AVG(note_val), 2) FROM notes WHERE etudiant_id = $1", {id});
    if (!moyenne.est_null(0, 0)) {
        fiche.moyenne = moyenne.texte(0, 0);
    }
    return fiche;
}

void Etudiant::Afficher_Informations_Etudiant(std::ostream& out) const {
    Affichage(out);
    const FicheEtudiant fiche = Informations();

    out << "\n=== Classes ===\n";
    if (fiche.classes.empty()) {
        out << "(aucune classe)\n";
    }
    for (const auto& classe : fiche.classes) {
        out << "- " << classe << '\n';
    }

    out << "\n=== Notes aux examens ===\n";
    if (fiche.notes.empty()) {
        out << "(aucune note)\n";
    }
    for (const auto& note : fiche.notes) {
        out << "Examen : " << note.examen << " (" << to_fr(note.date) << ") - Matière : " << note.matiere
            << " - Note : " << note.note << "/20\n";
    }

    out << "\n=== Moyenne générale ===\n";
    out << "Moyenne : " << (fiche.moyenne ? *fiche.moyenne + "/20" : std::string("pas de notes")) << '\n';
}

}  // namespace school
