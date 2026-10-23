#include "school/utilisateurs.hpp"

#include "validation.hpp"

#include <algorithm>
#include <utility>

namespace school {

Enseignant::Enseignant(int id, std::string nom, std::string email, std::optional<Matiere> matiere,
                       std::vector<Classe> classes, Database& db)
    : Utilisateur(id, std::move(nom), std::move(email)),
      matiere_(std::move(matiere)),
      classes_(std::move(classes)),
      db_(&db) {}

Enseignant Enseignant::Charger(Database& db, int enseignant_id) {
    Resultat res = db.executer(
        "SELECT e.nom, e.email, m.matiere_id, m.nom "
        "FROM enseignants e LEFT JOIN matieres m ON m.matiere_id = e.matiere_id "
        "WHERE e.enseignant_id = $1",
        {param(enseignant_id)});
    if (res.lignes() == 0) {
        throw ErreurMetier("Enseignant introuvable (ID " + std::to_string(enseignant_id) + ").");
    }
    std::optional<Matiere> matiere;
    if (auto matiere_id = res.entier_optionnel(0, 2)) {
        matiere.emplace(*matiere_id, res.texte(0, 3));
    }

    Resultat classes_res = db.executer(
        "SELECT c.classe_id, c.nom FROM classes c "
        "JOIN enseignants_classes ec ON ec.classe_id = c.classe_id "
        "WHERE ec.enseignant_id = $1 ORDER BY c.nom",
        {param(enseignant_id)});
    std::vector<Classe> classes;
    for (int i = 0; i < classes_res.lignes(); ++i) {
        classes.emplace_back(classes_res.entier(i, 0), classes_res.texte(i, 1));
    }
    return Enseignant(enseignant_id, res.texte(0, 0), res.texte(0, 1), std::move(matiere), std::move(classes), db);
}

void Enseignant::Affichage(std::ostream& out) const {
    out << "ID Enseignant : " << GetUtilisateurId() << ", Nom : " << nom_ << ", Email : " << email_ << '\n';
    if (matiere_) {
        matiere_->Affichage(out);
    } else {
        out << "Matière : (aucune matière assignée)\n";
    }
    if (classes_.empty()) {
        out << "Classes : (aucune classe assignée)\n";
    }
    for (const auto& classe : classes_) {
        classe.Affichage(out);
    }
}

Examen Enseignant::Creer_Examen(const std::string& titre, const std::string& description, const Date& date_examen,
                                int classe_id) {
    const std::string titre_ok = detail::exiger_texte(titre, kLongueurMaxTitre, "Titre");
    const std::string description_ok = trim(description);
    if (description_ok.size() > kLongueurMaxDescription) {
        throw ErreurMetier("Description trop longue (" + std::to_string(kLongueurMaxDescription) +
                           " caractères au plus).");
    }
    detail::exiger_date(date_examen, "Date de l'examen");

    // La matière est relue en base : l'administrateur a pu la changer depuis la connexion.
    Resultat matiere_res = db_->executer(
        "SELECT m.matiere_id, m.nom FROM enseignants e JOIN matieres m ON m.matiere_id = e.matiere_id "
        "WHERE e.enseignant_id = $1",
        {param(GetUtilisateurId())});
    if (matiere_res.lignes() == 0) {
        throw ErreurMetier("Aucune matière ne vous est assignée : impossible de créer un examen.");
    }
    Matiere matiere(matiere_res.entier(0, 0), matiere_res.texte(0, 1));

    // 1. Vérifier que l'enseignant est assigné à la classe.
    Resultat classe_res = db_->executer(
        "SELECT c.nom FROM enseignants_classes ec JOIN classes c ON c.classe_id = ec.classe_id "
        "WHERE ec.enseignant_id = $1 AND ec.classe_id = $2",
        {param(GetUtilisateurId()), param(classe_id)});
    if (classe_res.lignes() == 0) {
        throw ErreurMetier("Vous n'êtes pas assigné à la classe " + std::to_string(classe_id) + ".");
    }
    Classe classe(classe_id, classe_res.texte(0, 0));

    // 2. Examen + liaisons classe/matière dans une seule transaction (tout ou rien).
    Transaction transaction(*db_);
    Resultat examen_res = db_->executer(
        "INSERT INTO examens (titre, description, date_examen, duree_minutes, enseignant_id) "
        "VALUES ($1, $2, $3::date, 60, $4) RETURNING examen_id",
        {param(titre_ok), param(description_ok), param(to_sql(date_examen)), param(GetUtilisateurId())});
    const int examen_id = examen_res.entier(0, 0);
    db_->executer("INSERT INTO examens_classes (examen_id, classe_id) VALUES ($1, $2)",
                  {param(examen_id), param(classe_id)});
    db_->executer("INSERT INTO examens_matieres (examen_id, matiere_id) VALUES ($1, $2)",
                  {param(examen_id), param(matiere.GetMatiereId())});
    transaction.valider();

    matiere_ = matiere;
    return Examen(examen_id, titre_ok, description_ok, date_examen, {classe}, {matiere});
}

Note Enseignant::Ajouter_Note(int etudiant_id, int examen_id, double note_val) {
    if (!(note_val >= 0.0 && note_val <= 20.0)) {
        throw ErreurMetier("La note doit être comprise entre 0 et 20.");
    }
    const auto ens = param(GetUtilisateurId());
    const auto etu = param(etudiant_id);
    const auto exa = param(examen_id);

    // 1. L'examen appartient à la matière de l'enseignant.
    if (db_->executer("SELECT 1 FROM examens_matieres em "
                      "JOIN enseignants e ON e.matiere_id = em.matiere_id "
                      "WHERE em.examen_id = $1 AND e.enseignant_id = $2",
                      {exa, ens})
            .lignes() == 0) {
        throw ErreurMetier("Cet examen n'existe pas ou n'appartient pas à votre matière.");
    }

    // 2. L'étudiant est dans une classe qui participe à l'examen.
    if (db_->executer("SELECT 1 FROM etudiants_classes ec "
                      "JOIN examens_classes exc ON exc.classe_id = ec.classe_id "
                      "WHERE ec.etudiant_id = $1 AND exc.examen_id = $2",
                      {etu, exa})
            .lignes() == 0) {
        throw ErreurMetier("Cet étudiant n'est pas dans une classe participant à cet examen.");
    }

    // 3. L'étudiant est dans une des classes de l'enseignant.
    if (db_->executer("SELECT 1 FROM etudiants_classes ec "
                      "JOIN enseignants_classes enc ON enc.classe_id = ec.classe_id "
                      "WHERE ec.etudiant_id = $1 AND enc.enseignant_id = $2",
                      {etu, ens})
            .lignes() == 0) {
        throw ErreurMetier("Cet étudiant n'est pas dans une de vos classes.");
    }

    // 4. Une seule note par étudiant et par examen (contrainte UNIQUE en base en plus de ce contrôle).
    if (db_->executer("SELECT 1 FROM notes WHERE etudiant_id = $1 AND examen_id = $2", {etu, exa}).lignes() > 0) {
        throw ErreurMetier("Cet étudiant a déjà une note pour cet examen.");
    }

    try {
        Resultat res = db_->executer(
            "INSERT INTO notes (note_val, etudiant_id, examen_id) VALUES ($1::numeric, $2, $3) RETURNING note_id",
            {param(format_note(note_val)), etu, exa});
        return Note(res.entier(0, 0), note_val, etudiant_id, examen_id);
    } catch (const ErreurBaseDeDonnees& e) {
        if (e.violation_unicite()) {
            throw ErreurMetier("Cet étudiant a déjà une note pour cet examen.");
        }
        throw;
    }
}

std::vector<Examen> Enseignant::Mes_Examens() const {
    Resultat res = db_->executer(
        "SELECT e.examen_id, e.titre, e.description, e.date_examen, c.classe_id, c.nom, m.matiere_id, m.nom "
        "FROM examens e "
        "JOIN examens_classes ec ON ec.examen_id = e.examen_id "
        "JOIN classes c ON c.classe_id = ec.classe_id "
        "JOIN examens_matieres em ON em.examen_id = e.examen_id "
        "JOIN matieres m ON m.matiere_id = em.matiere_id "
        "WHERE e.enseignant_id = $1 "
        "ORDER BY e.date_examen, e.examen_id, c.nom, m.nom",
        {param(GetUtilisateurId())});

    // Les lignes d'un même examen sont consécutives (tri par examen_id) : on les regroupe.
    struct Brouillon {
        int id;
        std::string titre;
        std::string description;
        Date date;
        std::vector<Classe> classes;
        std::vector<Matiere> matieres;
    };
    std::vector<Brouillon> brouillons;
    for (int i = 0; i < res.lignes(); ++i) {
        const int id = res.entier(i, 0);
        if (brouillons.empty() || brouillons.back().id != id) {
            brouillons.push_back({id, res.texte(i, 1), res.texte(i, 2),
                                  parse_date_sql(res.texte(i, 3)).value_or(Date{}), {}, {}});
        }
        Brouillon& b = brouillons.back();
        const int classe_id = res.entier(i, 4);
        const int matiere_id = res.entier(i, 6);
        if (std::none_of(b.classes.begin(), b.classes.end(),
                         [&](const Classe& c) { return c.GetClasseId() == classe_id; })) {
            b.classes.emplace_back(classe_id, res.texte(i, 5));
        }
        if (std::none_of(b.matieres.begin(), b.matieres.end(),
                         [&](const Matiere& m) { return m.GetMatiereId() == matiere_id; })) {
            b.matieres.emplace_back(matiere_id, res.texte(i, 7));
        }
    }

    std::vector<Examen> examens;
    examens.reserve(brouillons.size());
    for (auto& b : brouillons) {
        examens.emplace_back(b.id, std::move(b.titre), std::move(b.description), b.date, std::move(b.classes),
                             std::move(b.matieres));
    }
    return examens;
}

std::vector<EtudiantDeClasse> Enseignant::Etudiants_De_La_Classe(int classe_id) const {
    if (db_->executer("SELECT 1 FROM enseignants_classes WHERE enseignant_id = $1 AND classe_id = $2",
                      {param(GetUtilisateurId()), param(classe_id)})
            .lignes() == 0) {
        throw ErreurMetier("Vous n'êtes pas assigné à la classe " + std::to_string(classe_id) + ".");
    }
    Resultat res = db_->executer(
        "SELECT e.etudiant_id, e.nom FROM etudiants e "
        "JOIN etudiants_classes ec ON ec.etudiant_id = e.etudiant_id "
        "WHERE ec.classe_id = $1 ORDER BY e.nom",
        {param(classe_id)});
    std::vector<EtudiantDeClasse> etudiants;
    for (int i = 0; i < res.lignes(); ++i) {
        etudiants.push_back({res.entier(i, 0), res.texte(i, 1)});
    }
    return etudiants;
}

}  // namespace school
