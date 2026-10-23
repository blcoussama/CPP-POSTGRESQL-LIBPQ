-- Schéma de la base « gestion scolaire » (PostgreSQL 13 ou plus récent).
-- Les mots de passe ne sont jamais stockés en clair : colonne mdp_hash = empreinte Argon2id (libsodium).
-- Les tables sont créées dans le schéma courant (search_path).

CREATE TABLE admins (
    admin_id   INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom        VARCHAR(100) NOT NULL,
    email      VARCHAR(254) NOT NULL UNIQUE,
    mdp_hash   TEXT         NOT NULL CHECK (mdp_hash LIKE '$argon2%')
);

CREATE TABLE parents (
    parent_id  INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom        VARCHAR(100) NOT NULL,
    email      VARCHAR(254) NOT NULL UNIQUE,
    mdp_hash   TEXT         NOT NULL CHECK (mdp_hash LIKE '$argon2%')
);

CREATE TABLE classes (
    classe_id  INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom        VARCHAR(100) NOT NULL UNIQUE
);

CREATE TABLE matieres (
    matiere_id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom        VARCHAR(100) NOT NULL UNIQUE
);

CREATE TABLE etudiants (
    etudiant_id    INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom            VARCHAR(100) NOT NULL,
    email          VARCHAR(254) NOT NULL UNIQUE,
    mdp_hash       TEXT         NOT NULL CHECK (mdp_hash LIKE '$argon2%'),
    date_naissance DATE         NOT NULL,
    parent_id      INTEGER REFERENCES parents (parent_id) ON DELETE SET NULL
);

CREATE TABLE enseignants (
    enseignant_id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom           VARCHAR(100) NOT NULL,
    email         VARCHAR(254) NOT NULL UNIQUE,
    mdp_hash      TEXT         NOT NULL CHECK (mdp_hash LIKE '$argon2%'),
    matiere_id    INTEGER REFERENCES matieres (matiere_id) ON DELETE SET NULL
);

CREATE TABLE etudiants_classes (
    etudiant_id INTEGER NOT NULL REFERENCES etudiants (etudiant_id) ON DELETE CASCADE,
    classe_id   INTEGER NOT NULL REFERENCES classes (classe_id) ON DELETE CASCADE,
    PRIMARY KEY (etudiant_id, classe_id)
);

CREATE TABLE enseignants_classes (
    enseignant_id INTEGER NOT NULL REFERENCES enseignants (enseignant_id) ON DELETE CASCADE,
    classe_id     INTEGER NOT NULL REFERENCES classes (classe_id) ON DELETE CASCADE,
    PRIMARY KEY (enseignant_id, classe_id)
);

CREATE TABLE examens (
    examen_id     INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    titre         VARCHAR(150) NOT NULL,
    description   VARCHAR(1000) NOT NULL DEFAULT '',
    date_examen   DATE         NOT NULL,
    duree_minutes INTEGER      NOT NULL DEFAULT 60 CHECK (duree_minutes > 0),
    enseignant_id INTEGER REFERENCES enseignants (enseignant_id) ON DELETE SET NULL
);

CREATE TABLE examens_classes (
    examen_id INTEGER NOT NULL REFERENCES examens (examen_id) ON DELETE CASCADE,
    classe_id INTEGER NOT NULL REFERENCES classes (classe_id) ON DELETE CASCADE,
    PRIMARY KEY (examen_id, classe_id)
);

CREATE TABLE examens_matieres (
    examen_id  INTEGER NOT NULL REFERENCES examens (examen_id) ON DELETE CASCADE,
    matiere_id INTEGER NOT NULL REFERENCES matieres (matiere_id) ON DELETE CASCADE,
    PRIMARY KEY (examen_id, matiere_id)
);

CREATE TABLE notes (
    note_id     INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    note_val    NUMERIC(4, 2) NOT NULL CHECK (note_val BETWEEN 0 AND 20),
    etudiant_id INTEGER NOT NULL REFERENCES etudiants (etudiant_id) ON DELETE CASCADE,
    examen_id   INTEGER NOT NULL REFERENCES examens (examen_id) ON DELETE CASCADE,
    UNIQUE (etudiant_id, examen_id)   -- une seule note par étudiant et par examen
);

CREATE INDEX idx_etudiants_parent        ON etudiants (parent_id);
CREATE INDEX idx_enseignants_matiere     ON enseignants (matiere_id);
CREATE INDEX idx_etudiants_classes_cl    ON etudiants_classes (classe_id);
CREATE INDEX idx_enseignants_classes_cl  ON enseignants_classes (classe_id);
CREATE INDEX idx_examens_enseignant      ON examens (enseignant_id);
CREATE INDEX idx_examens_classes_cl      ON examens_classes (classe_id);
CREATE INDEX idx_notes_examen            ON notes (examen_id);
