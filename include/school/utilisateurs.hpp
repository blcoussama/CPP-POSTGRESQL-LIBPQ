#pragma once

#include "school/database.hpp"
#include "school/date.hpp"
#include "school/modeles.hpp"

#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace school {

enum class TypeCompte { Admin, Enseignant, Parent, Etudiant };

std::string libelle(TypeCompte type);

// ---------------------------------------------------------------- UTILISATEUR (classe abstraite)
// Le mot de passe n'est plus stocké dans les objets : seule son empreinte Argon2id existe, en base.
class Utilisateur {
public:
    Utilisateur(int id, std::string nom, std::string email);
    virtual ~Utilisateur() = default;

    virtual void Affichage(std::ostream& out) const = 0;
    virtual TypeCompte Type() const = 0;

    int GetUtilisateurId() const { return utilisateur_id_; }
    const std::string& GetNom() const { return nom_; }
    const std::string& GetEmail() const { return email_; }

protected:
    std::string nom_;
    std::string email_;

private:
    int utilisateur_id_;
};

// ---------------------------------------------------------------- PARENT
class Parent : public Utilisateur {
public:
    Parent(int id, std::string nom, std::string email, Database& db);

    // Charge un parent depuis la base ; lève ErreurMetier s'il n'existe pas.
    static Parent Charger(Database& db, int parent_id);

    void Affichage(std::ostream& out) const override;
    TypeCompte Type() const override { return TypeCompte::Parent; }
    int GetParentId() const { return GetUtilisateurId(); }

    // Notes de tous les enfants rattachés à ce parent (et uniquement les siens).
    std::vector<ResultatEnfant> Voir_Resultats_Enfants() const;

private:
    Database* db_;
};

// ---------------------------------------------------------------- ETUDIANT
class Etudiant : public Utilisateur {
public:
    Etudiant(int id, std::string nom, std::string email, const Date& date_naissance,
             std::optional<Parent> parent, std::vector<Classe> classes, Database& db);

    static Etudiant Charger(Database& db, int etudiant_id);

    void Affichage(std::ostream& out) const override;
    TypeCompte Type() const override { return TypeCompte::Etudiant; }

    const Date& GetDateNaissance() const { return date_naissance_; }
    const std::optional<Parent>& GetParent() const { return parent_; }
    const std::vector<Classe>& GetClasses() const { return classes_; }

    // Classes, notes aux examens et moyenne générale.
    FicheEtudiant Informations() const;
    void Afficher_Informations_Etudiant(std::ostream& out) const;

private:
    Date date_naissance_;
    std::optional<Parent> parent_;
    std::vector<Classe> classes_;
    Database* db_;
};

// ---------------------------------------------------------------- ENSEIGNANT
class Enseignant : public Utilisateur {
public:
    Enseignant(int id, std::string nom, std::string email, std::optional<Matiere> matiere,
               std::vector<Classe> classes, Database& db);

    static Enseignant Charger(Database& db, int enseignant_id);

    void Affichage(std::ostream& out) const override;
    TypeCompte Type() const override { return TypeCompte::Enseignant; }

    const std::optional<Matiere>& GetMatiere() const { return matiere_; }
    const std::vector<Classe>& GetClasses() const { return classes_; }

    // Crée un examen de sa matière pour une de ses classes (transaction : examen + liaisons).
    Examen Creer_Examen(const std::string& titre, const std::string& description, const Date& date_examen,
                        int classe_id);

    // Ajoute la note d'un étudiant après les vérifications de la version d'origine :
    // examen de sa matière, étudiant inscrit dans une classe de l'examen et dans une de ses classes,
    // pas de note existante, note entre 0 et 20.
    Note Ajouter_Note(int etudiant_id, int examen_id, double note_val);

    std::vector<Examen> Mes_Examens() const;
    std::vector<EtudiantDeClasse> Etudiants_De_La_Classe(int classe_id) const;

private:
    std::optional<Matiere> matiere_;
    std::vector<Classe> classes_;
    Database* db_;
};

// ---------------------------------------------------------------- ADMIN
class Admin : public Utilisateur {
public:
    Admin(int id, std::string nom, std::string email, Database& db);

    static Admin Charger(Database& db, int admin_id);

    void Affichage(std::ostream& out) const override;  // n'affiche jamais de mot de passe
    TypeCompte Type() const override { return TypeCompte::Admin; }

    int Ajouter_Admin(const std::string& nom, const std::string& email, const std::string& mdp);
    void Supprimer_Admin(int admin_id);

    Classe Creer_Classe(const std::string& nom);
    Matiere Creer_Matiere(const std::string& nom);
    Parent Creer_Parent(const std::string& nom, const std::string& email, const std::string& mdp);
    Etudiant Creer_Etudiant(const std::string& nom, const std::string& email, const std::string& mdp,
                            const Date& date_naissance);
    Enseignant Creer_Enseignant(const std::string& nom, const std::string& email, const std::string& mdp);

    // Les assignations renvoient false si le lien existait déjà, et lèvent ErreurMetier si un ID est inconnu.
    void Assigner_Parent_a_Etudiant(int etudiant_id, int parent_id);
    bool Assigner_Etudiant_a_Classe(int etudiant_id, int classe_id);
    bool Assigner_Matiere_a_Enseignant(int enseignant_id, int matiere_id);
    bool Assigner_Enseignant_a_Classe(int enseignant_id, int classe_id);

    Matiere Recuperer_Matiere(const std::string& nom);
    Matiere Recuperer_Matiere_par_ID(int matiere_id);
    Enseignant Recuperer_Enseignant_par_ID(int enseignant_id);
    Parent Recuperer_Parent_par_ID(int parent_id);
    Etudiant Recuperer_Etudiant_par_ID(int etudiant_id);
    std::vector<Classe> Recuperer_Classes_Etudiant(int etudiant_id);

    // Moyenne de chaque étudiant de la classe, calculée sur les examens de cette classe.
    MoyennesClasse Calculer_Moyennes_Etudiants(int classe_id);

    std::vector<Classe> Lister_Classes() const;
    std::vector<Matiere> Lister_Matieres() const;
    std::vector<CompteResume> Lister_Comptes(TypeCompte type) const;

private:
    Database* db_;
};

// ---------------------------------------------------------------- Comptes et authentification

bool Existe_Admin(Database& db);

// Crée le tout premier administrateur ; lève ErreurMetier si un administrateur existe déjà.
int Creer_Premier_Admin(Database& db, const std::string& nom, const std::string& email, const std::string& mdp);

// Renvoie l'ID du compte si l'email existe pour ce type de compte et si le mot de passe correspond.
std::optional<int> Authentifier(Database& db, TypeCompte type, const std::string& email, const std::string& mdp);

}  // namespace school
