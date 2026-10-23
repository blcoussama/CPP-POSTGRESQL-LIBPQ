#include "school/utilisateurs.hpp"

#include "validation.hpp"

namespace school {

bool Existe_Admin(Database& db) {
    return db.executer("SELECT 1 FROM admins LIMIT 1").lignes() > 0;
}

int Creer_Premier_Admin(Database& db, const std::string& nom, const std::string& email, const std::string& mdp) {
    const std::string nom_ok = detail::exiger_nom(nom);
    const std::string email_ok = detail::exiger_email(email);
    const std::string empreinte = detail::exiger_empreinte(mdp);

    // Le verrou empêche deux sessions simultanées de créer chacune un « premier » administrateur.
    Transaction transaction(db);
    db.executer("LOCK TABLE admins IN SHARE ROW EXCLUSIVE MODE");
    if (Existe_Admin(db)) {
        throw ErreurMetier("Un administrateur existe déjà : connectez-vous avec son compte pour en ajouter d'autres.");
    }
    const int id = db.executer("INSERT INTO admins (nom, email, mdp_hash) VALUES ($1, $2, $3) RETURNING admin_id",
                               {param(nom_ok), param(email_ok), param(empreinte)})
                       .entier(0, 0);
    transaction.valider();
    return id;
}

std::optional<int> Authentifier(Database& db, TypeCompte type, const std::string& email, const std::string& mdp) {
    const char* sql = nullptr;
    switch (type) {
        case TypeCompte::Admin: sql = "SELECT admin_id, mdp_hash FROM admins WHERE email = $1"; break;
        case TypeCompte::Enseignant: sql = "SELECT enseignant_id, mdp_hash FROM enseignants WHERE email = $1"; break;
        case TypeCompte::Parent: sql = "SELECT parent_id, mdp_hash FROM parents WHERE email = $1"; break;
        case TypeCompte::Etudiant: sql = "SELECT etudiant_id, mdp_hash FROM etudiants WHERE email = $1"; break;
    }
    Resultat res = db.executer(sql, {param(detail::normaliser_email(email))});
    if (res.lignes() == 0) {
        // Vérification factice : la réponse prend le même temps que l'e-mail existe ou non.
        static const std::string empreinte_factice = hacher_mot_de_passe("mot-de-passe-factice");
        (void)verifier_mot_de_passe(empreinte_factice, mdp);
        return std::nullopt;
    }
    if (!verifier_mot_de_passe(res.texte(0, 1), mdp)) {
        return std::nullopt;
    }
    return res.entier(0, 0);
}

}  // namespace school
