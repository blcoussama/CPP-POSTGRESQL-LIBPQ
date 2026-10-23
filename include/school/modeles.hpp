#pragma once

#include "school/date.hpp"

#include <cstddef>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace school {

// Règle métier non respectée (classe inconnue, note en double, enseignant non assigné...).
class ErreurMetier : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Longueurs maximales, identiques aux contraintes de sql/schema.sql.
constexpr std::size_t kLongueurMaxNom = 100;
constexpr std::size_t kLongueurMaxEmail = 254;
constexpr std::size_t kLongueurMaxTitre = 150;
constexpr std::size_t kLongueurMaxDescription = 1000;

// ---------------------------------------------------------------- MATIERE
class Matiere {
public:
    Matiere(int id, std::string nom);

    int GetMatiereId() const { return matiere_id_; }
    const std::string& GetNom() const { return nom_; }
    void Affichage(std::ostream& out) const;

private:
    int matiere_id_;
    std::string nom_;
};

// ---------------------------------------------------------------- CLASSE
class Classe {
public:
    Classe(int id, std::string nom);

    int GetClasseId() const { return classe_id_; }
    const std::string& GetNom() const { return nom_; }
    void Affichage(std::ostream& out) const;

private:
    int classe_id_;
    std::string nom_;
};

// ---------------------------------------------------------------- EXAMEN
class Examen {
public:
    Examen(int id, std::string titre, std::string description, const Date& date,
           std::vector<Classe> classes, std::vector<Matiere> matieres);

    int GetExamenId() const { return examen_id_; }
    const std::string& GetTitre() const { return titre_; }
    const std::string& GetDescription() const { return description_; }
    const Date& GetDate() const { return date_examen_; }
    const std::vector<Classe>& GetClasses() const { return classes_; }
    const std::vector<Matiere>& GetMatieres() const { return matieres_; }
    void Affichage(std::ostream& out) const;

private:
    int examen_id_;
    std::string titre_;
    std::string description_;
    Date date_examen_;
    std::vector<Classe> classes_;
    std::vector<Matiere> matieres_;
};

// ---------------------------------------------------------------- NOTE
class Note {
public:
    Note(int id, double valeur, int etudiant_id, int examen_id);

    int GetNoteId() const { return note_id_; }
    double GetValeur() const { return valeur_; }
    int GetEtudiantId() const { return etudiant_id_; }
    int GetExamenId() const { return examen_id_; }
    void Affichage(std::ostream& out) const;

private:
    int note_id_;
    double valeur_;
    int etudiant_id_;
    int examen_id_;
};

// ---------------------------------------------------------------- Structures de résultats

struct ResultatEnfant {        // une ligne de Parent::Voir_Resultats_Enfants
    std::string enfant;
    std::string examen;
    std::string matiere;
    std::string note;           // texte renvoyé par PostgreSQL (NUMERIC(4,2)), ex. "15.50"
};

struct NoteExamen {            // une note dans la fiche d'un étudiant
    std::string examen;
    std::string matiere;
    Date date;
    std::string note;
};

struct FicheEtudiant {
    std::vector<std::string> classes;
    std::vector<NoteExamen> notes;
    std::optional<std::string> moyenne;  // absente si l'étudiant n'a aucune note
};

struct MoyenneEtudiant {       // une ligne de Admin::Calculer_Moyennes_Etudiants
    int etudiant_id = 0;
    std::string nom;
    int nombre_notes = 0;
    std::optional<std::string> moyenne;
};

struct MoyennesClasse {
    int classe_id = 0;
    std::string nom_classe;
    std::vector<MoyenneEtudiant> etudiants;
};

struct EtudiantDeClasse {
    int etudiant_id = 0;
    std::string nom;
};

struct CompteResume {          // ligne d'une liste de comptes (sans aucune donnée de mot de passe)
    int id = 0;
    std::string nom;
    std::string email;
    std::string complement;     // matière d'un enseignant, parent d'un étudiant...
};

}  // namespace school
