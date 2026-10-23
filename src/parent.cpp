#include "school/utilisateurs.hpp"

#include <utility>

namespace school {

// ---------------------------------------------------------------- PARENT

Parent::Parent(int id, std::string nom, std::string email, Database& db)
    : Utilisateur(id, std::move(nom), std::move(email)), db_(&db) {}

Parent Parent::Charger(Database& db, int parent_id) {
    Resultat res = db.executer("SELECT nom, email FROM parents WHERE parent_id = $1", {param(parent_id)});
    if (res.lignes() == 0) {
        throw ErreurMetier("Parent introuvable (ID " + std::to_string(parent_id) + ").");
    }
    return Parent(parent_id, res.texte(0, 0), res.texte(0, 1), db);
}

void Parent::Affichage(std::ostream& out) const {
    out << "ID Parent : " << GetUtilisateurId() << ", Nom : " << nom_ << ", Email : " << email_ << '\n';
}

std::vector<ResultatEnfant> Parent::Voir_Resultats_Enfants() const {
    static const char* const sql = R"(
        SELECT et.nom, ex.titre, mat.nom, n.note_val
        FROM etudiants et
        JOIN notes n             ON n.etudiant_id = et.etudiant_id
        JOIN examens ex          ON ex.examen_id = n.examen_id
        JOIN examens_matieres em ON em.examen_id = ex.examen_id
        JOIN matieres mat        ON mat.matiere_id = em.matiere_id
        WHERE et.parent_id = $1
        ORDER BY et.nom, ex.date_examen, ex.titre, mat.nom)";

    Resultat res = db_->executer(sql, {param(GetParentId())});
    std::vector<ResultatEnfant> resultats;
    resultats.reserve(static_cast<std::size_t>(res.lignes()));
    for (int i = 0; i < res.lignes(); ++i) {
        resultats.push_back({res.texte(i, 0), res.texte(i, 1), res.texte(i, 2), res.texte(i, 3)});
    }
    return resultats;
}

}  // namespace school
