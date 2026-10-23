#include "school/modeles.hpp"

#include "school/saisie.hpp"

#include <utility>

namespace school {

Matiere::Matiere(int id, std::string nom) : matiere_id_(id), nom_(std::move(nom)) {}

void Matiere::Affichage(std::ostream& out) const {
    out << "ID Matière : " << matiere_id_ << ", Nom : " << nom_ << '\n';
}

Classe::Classe(int id, std::string nom) : classe_id_(id), nom_(std::move(nom)) {}

void Classe::Affichage(std::ostream& out) const {
    out << "ID Classe : " << classe_id_ << ", Nom : " << nom_ << '\n';
}

Examen::Examen(int id, std::string titre, std::string description, const Date& date,
               std::vector<Classe> classes, std::vector<Matiere> matieres)
    : examen_id_(id),
      titre_(std::move(titre)),
      description_(std::move(description)),
      date_examen_(date),
      classes_(std::move(classes)),
      matieres_(std::move(matieres)) {}

void Examen::Affichage(std::ostream& out) const {
    out << "ID Examen : " << examen_id_ << '\n'
        << "Titre : " << titre_ << '\n'
        << "Description : " << description_ << '\n'
        << "Date de l'examen : " << to_fr(date_examen_) << '\n';
    for (const auto& classe : classes_) {
        classe.Affichage(out);
    }
    for (const auto& matiere : matieres_) {
        matiere.Affichage(out);
    }
}

Note::Note(int id, double valeur, int etudiant_id, int examen_id)
    : note_id_(id), valeur_(valeur), etudiant_id_(etudiant_id), examen_id_(examen_id) {}

void Note::Affichage(std::ostream& out) const {
    out << "ID Note : " << note_id_ << ", Note : " << format_note(valeur_) << "/20, Étudiant : " << etudiant_id_
        << ", Examen : " << examen_id_ << '\n';
}

}  // namespace school
