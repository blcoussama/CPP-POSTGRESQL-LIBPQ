-- Données de démonstration ENTIÈREMENT FICTIVES (noms, e-mails et dates inventés).
-- À charger après schema.sql. Mot de passe de tous les comptes de démo : Demo2026!
-- Les empreintes Argon2id ci-dessous ont été produites par : printf 'Demo2026!\n' | school_cli --hash-password

BEGIN;

INSERT INTO admins (nom, email, mdp_hash) VALUES
    ('Admin Démo', 'admin@ecole.example', '$argon2id$v=19$m=65536,t=2,p=1$B30pmz/IcZLiyONeGCWYLw$KbEvAuG4GBOPDvBREDmxRA4qjQqnwgHVaOlhQ4ZBpBA');

INSERT INTO classes (nom) VALUES ('3IIR G3'), ('4IIR G4');

INSERT INTO matieres (nom) VALUES ('Programmation Orientée Objet'), ('Programmation Java');

INSERT INTO parents (nom, email, mdp_hash) VALUES
    ('Jean DUPONT',  'jean.dupont@example.com',  '$argon2id$v=19$m=65536,t=2,p=1$ntihHCHqUY3aT1XGd+ohTA$WQx6fyD7dcbpk+OZxQN3AUIg7eBj4bnQqcmoqI3j6TQ'),
    ('Marie DUPONT', 'marie.dupont@example.com', '$argon2id$v=19$m=65536,t=2,p=1$D1pW+FccjxJ5DWbgrT9i1w$lvM1b+r2i0mQHPMOrTClZdc1PPD69ZpuxQLbXrOHFiU');

INSERT INTO etudiants (nom, email, mdp_hash, date_naissance, parent_id) VALUES
    ('Lucas DUPONT', 'lucas.dupont@example.com', '$argon2id$v=19$m=65536,t=2,p=1$196BJaiBQxLeWvsHH+75XA$fHtpMG0MJSBQR3BX5Xas62UWMqaDLORagK1eRkBngAw', '2010-09-12',
        (SELECT parent_id FROM parents WHERE email = 'jean.dupont@example.com')),
    ('Emma DUPONT',  'emma.dupont@example.com',  '$argon2id$v=19$m=65536,t=2,p=1$JbfGlVNSH145epKWVmR6GA$43jiL1LYL3Uw4bZlexzo+uOC/LbBvIuJ1Un9S8hvhdw', '2011-06-25',
        (SELECT parent_id FROM parents WHERE email = 'marie.dupont@example.com')),
    ('Inès LEROY',   'ines.leroy@example.com',   '$argon2id$v=19$m=65536,t=2,p=1$GhmyGkD5apDyzI6/c4Gnhg$01HGsknzn1xr3lNy3DxSTKi4BvOGm08ZNe1Ev54If+w', '2010-02-03', NULL);

INSERT INTO enseignants (nom, email, mdp_hash, matiere_id) VALUES
    ('Claire MARTIN', 'claire.martin@ecole.example', '$argon2id$v=19$m=65536,t=2,p=1$1pssNIkzmpok41/J6yv7yQ$7gLde+fohZRPqX3VU3HnFHEJYrk2OZCgEI1aAqUwS3Y',
        (SELECT matiere_id FROM matieres WHERE nom = 'Programmation Orientée Objet')),
    ('Paul BERNARD',  'paul.bernard@ecole.example',  '$argon2id$v=19$m=65536,t=2,p=1$37/Iv4CnitC7o17Pt5AvhQ$A6XhwPpPBM/1kviTzaYmBfMPNNcXBIWBR+noqL1EQ9s',
        (SELECT matiere_id FROM matieres WHERE nom = 'Programmation Java'));

INSERT INTO etudiants_classes (etudiant_id, classe_id)
SELECT e.etudiant_id, c.classe_id
FROM (VALUES ('lucas.dupont@example.com', '3IIR G3'),
             ('ines.leroy@example.com',   '3IIR G3'),
             ('emma.dupont@example.com',  '4IIR G4')) AS v (email, classe)
JOIN etudiants e ON e.email = v.email
JOIN classes c   ON c.nom = v.classe;

INSERT INTO enseignants_classes (enseignant_id, classe_id)
SELECT e.enseignant_id, c.classe_id
FROM (VALUES ('claire.martin@ecole.example', '3IIR G3'),
             ('paul.bernard@ecole.example',  '4IIR G4')) AS v (email, classe)
JOIN enseignants e ON e.email = v.email
JOIN classes c     ON c.nom = v.classe;

-- Examens de la version d'origine du projet.
INSERT INTO examens (titre, description, date_examen, enseignant_id) VALUES
    ('Contrôle de P.O.O', 'Chapitre 5 : fonctions virtuelles', '2025-01-30',
        (SELECT enseignant_id FROM enseignants WHERE email = 'claire.martin@ecole.example')),
    ('Contrôle de Java',  'Chapitre 3 : classes',              '2025-02-15',
        (SELECT enseignant_id FROM enseignants WHERE email = 'paul.bernard@ecole.example'));

INSERT INTO examens_classes (examen_id, classe_id)
SELECT x.examen_id, c.classe_id
FROM (VALUES ('Contrôle de P.O.O', '3IIR G3'), ('Contrôle de Java', '4IIR G4')) AS v (titre, classe)
JOIN examens x ON x.titre = v.titre
JOIN classes c ON c.nom = v.classe;

INSERT INTO examens_matieres (examen_id, matiere_id)
SELECT x.examen_id, e.matiere_id
FROM examens x
JOIN enseignants e ON e.enseignant_id = x.enseignant_id;

INSERT INTO notes (note_val, etudiant_id, examen_id)
SELECT v.note, e.etudiant_id, x.examen_id
FROM (VALUES (15.50, 'lucas.dupont@example.com', 'Contrôle de P.O.O'),
             (17.00, 'emma.dupont@example.com',  'Contrôle de Java')) AS v (note, email, titre)
JOIN etudiants e ON e.email = v.email
JOIN examens x   ON x.titre = v.titre;

COMMIT;
