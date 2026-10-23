# CPP-POSTGRESQL-LIBPQ : gestion scolaire en C++ et PostgreSQL

[![CI](https://github.com/blcoussama/CPP-POSTGRESQL-LIBPQ/actions/workflows/ci.yml/badge.svg)](https://github.com/blcoussama/CPP-POSTGRESQL-LIBPQ/actions/workflows/ci.yml)

Application console en C++17 qui gère une école (classes, matières, enseignants, élèves, parents, examens, notes
et moyennes) dans une base PostgreSQL, interrogée directement avec **libpq**, l'API C officielle de PostgreSQL.

## Fonctionnalités

Un menu interactif propose un espace par rôle. Chaque espace demande une connexion par e-mail et mot de passe.

| Rôle | Ce qu'il peut faire |
|---|---|
| Administrateur | créer des classes, des matières et des comptes (parents, étudiants, enseignants, administrateurs) ; assigner un parent à un étudiant, un étudiant ou un enseignant à une classe, une matière à un enseignant ; afficher la fiche d'un étudiant ; calculer les moyennes d'une classe ; supprimer un administrateur (sauf lui-même) ; lister les classes, matières et comptes |
| Enseignant | voir sa matière, ses classes et leurs étudiants ; lister ses examens ; créer un examen pour une de ses classes ; noter un étudiant |
| Parent | voir les notes de ses enfants, et seulement des siens |
| Étudiant | voir ses informations, ses classes, ses notes et sa moyenne générale |

Règles métier appliquées :

- un enseignant ne crée un examen que pour une classe à laquelle il est assigné, et dans sa matière ;
- une note n'est acceptée que si l'examen est de la matière de l'enseignant, si l'étudiant est dans une classe de l'examen
  et dans une classe de l'enseignant, et s'il n'a pas déjà une note pour cet examen (contrainte `UNIQUE` en base aussi) ;
- les notes vont de 0 à 20 avec deux décimales au plus (« 15,5 » et « 15.5 » sont acceptés) ;
- la moyenne d'une classe ne prend en compte que les examens de cette classe ; « pas de notes » n'est plus confondu avec 0.

Le menu a aussi une entrée « Créer le premier administrateur », qui ne fonctionne que tant qu'aucun administrateur n'existe.

## Stack

- **C++17**, compilé avec GCC 13 (Ubuntu 24.04) ; CMake 3.20 ou plus récent
- **PostgreSQL** 13 ou plus récent (testé en 16 et 17), via **libpq** (`libpq-dev`)
- **libsodium** (`libsodium-dev`) : hachage des mots de passe avec `crypto_pwhash_str` (Argon2id)
- **GoogleTest** 1.15.2 (téléchargé par CMake, archive vérifiée par SHA-256) pour les tests
- Docker Compose pour la base locale, GitHub Actions pour la CI

## Architecture

```
include/school/        en-têtes publics
  config.hpp           lecture des variables PG_DB_* (sans getenv non vérifié)
  database.hpp         connexion RAII, Resultat RAII (PQclear automatique), Transaction, PQexecParams
  mot_de_passe.hpp     hachage et vérification Argon2id (libsodium)
  date.hpp, saisie.hpp fonctions pures : dates, entiers, notes, e-mails (testées unitairement)
  modeles.hpp          Classe, Matiere, Examen, Note et structures de résultats
  utilisateurs.hpp     Utilisateur (abstraite) -> Admin, Enseignant, Parent, Etudiant
  console.hpp          saisies validées (redemande en cas d'erreur, mot de passe masqué)
  menu.hpp             menu interactif par rôle
src/                   une implémentation par en-tête, plus main.cpp
sql/schema.sql         schéma de la base
sql/seed_demo.sql      données de démonstration fictives
tests/unit/            tests unitaires (sans base)
tests/integration/     tests des classes métier contre PostgreSQL
tests/e2e/             scénario complet joué dans le menu (bash + psql)
```

Le code est compilé en une bibliothèque statique `school_core`, utilisée par l'exécutable `school_cli` et par les tests.

## Schéma de la base

```mermaid
erDiagram
    parents ||--o{ etudiants : "parent_id"
    matieres ||--o{ enseignants : "matiere_id"
    etudiants ||--o{ etudiants_classes : ""
    classes ||--o{ etudiants_classes : ""
    enseignants ||--o{ enseignants_classes : ""
    classes ||--o{ enseignants_classes : ""
    enseignants ||--o{ examens : "enseignant_id"
    examens ||--o{ examens_classes : ""
    classes ||--o{ examens_classes : ""
    examens ||--o{ examens_matieres : ""
    matieres ||--o{ examens_matieres : ""
    etudiants ||--o{ notes : ""
    examens ||--o{ notes : ""

    admins { int admin_id PK
             varchar nom
             varchar email UK
             text mdp_hash }
    parents { int parent_id PK
              varchar nom
              varchar email UK
              text mdp_hash }
    etudiants { int etudiant_id PK
                varchar nom
                varchar email UK
                text mdp_hash
                date date_naissance
                int parent_id FK }
    enseignants { int enseignant_id PK
                  varchar nom
                  varchar email UK
                  text mdp_hash
                  int matiere_id FK }
    classes { int classe_id PK
              varchar nom UK }
    matieres { int matiere_id PK
               varchar nom UK }
    examens { int examen_id PK
              varchar titre
              varchar description
              date date_examen
              int duree_minutes
              int enseignant_id FK }
    notes { int note_id PK
            numeric note_val "0 à 20"
            int etudiant_id FK
            int examen_id FK }
```

Les tables `etudiants_classes`, `enseignants_classes`, `examens_classes` et `examens_matieres` sont des tables de liaison
(clé primaire composée). Les colonnes `mdp_hash` ont une contrainte `CHECK (mdp_hash LIKE '$argon2%')` : la base refuse un
mot de passe en clair. Détail complet dans [`sql/schema.sql`](sql/schema.sql).

## Compilation

Dépendances (Debian / Ubuntu) :

```bash
sudo apt-get install -y g++ cmake libpq-dev libsodium-dev postgresql-client
```

Build (le premier `cmake` télécharge GoogleTest ; `-DSCHOOL_BUILD_TESTS=OFF` pour s'en passer) :

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
```

Le binaire est `build/school_cli`. Le code compile sans avertissement avec
`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion` (option `-DSCHOOL_WARNINGS_AS_ERRORS=ON` en CI).
Sous Windows, CMake fonctionne avec libpq et libsodium installés par vcpkg, mais cette configuration n'a pas été testée.

## Lancement avec Docker pour la base

```bash
export PG_DB_PASSWORD='choisissez-un-mot-de-passe-local'
docker compose up -d          # PostgreSQL 17 sur 127.0.0.1:5433, schéma + données de démo chargés au 1er démarrage

export PG_DB_HOST=localhost PG_DB_PORT=5433 PG_DB_NAME=school PG_DB_USER=school
./build/school_cli
```

Comptes de démonstration (données fictives de `sql/seed_demo.sql`), tous avec le mot de passe `Demo2026!` :

| Rôle | E-mail |
|---|---|
| Administrateur | `admin@ecole.example` |
| Enseignants | `claire.martin@ecole.example` (P.O.O, 3IIR G3), `paul.bernard@ecole.example` (Java, 4IIR G4) |
| Parents | `jean.dupont@example.com`, `marie.dupont@example.com` |
| Étudiants | `lucas.dupont@example.com`, `emma.dupont@example.com`, `ines.leroy@example.com` |

Pour une base existante sans Docker : `psql -f sql/schema.sql`, puis éventuellement `psql -f sql/seed_demo.sql`, ou
l'entrée « Créer le premier administrateur » du menu. `school_cli --hash-password` lit un mot de passe sur l'entrée
standard et affiche son empreinte Argon2id, pour préparer des comptes dans un script SQL.

## Variables d'environnement

| Variable | Rôle | Défaut |
|---|---|---|
| `PG_DB_HOST` | hôte PostgreSQL (nom ou adresse) | `localhost` |
| `PG_DB_PORT` | port (entier 1 à 65535, vérifié) | `5432` |
| `PG_DB_NAME` | base | obligatoire |
| `PG_DB_USER` | utilisateur | obligatoire |
| `PG_DB_PASSWORD` | mot de passe | facultatif (trust, peer ou `~/.pgpass`) |
| `PG_DB_SSLMODE` | mode SSL de libpq (`disable`, `require`, `verify-full`...) | défaut de libpq |

Une variable obligatoire absente, un port invalide ou une connexion impossible arrêtent le programme avec un message
clair (codes de sortie 2 et 1). La fin de l'entrée standard (Ctrl+D) arrête le menu proprement.

## Démonstration

Extrait d'une session réelle contre la base Docker ci-dessus. L'entrée était envoyée par un tube : le programme réaffiche
alors chaque saisie et masque les mots de passe ; dans un terminal, le mot de passe est saisi sans écho. Les menus
répétés sont coupés (`[...]`).

```text
$ ./build/school_cli
Connexion à PostgreSQL réussie (base "school" sur localhost:55440).

===== Gestion scolaire (C++ / PostgreSQL) =====
1. Espace administrateur
2. Espace enseignant
3. Espace parent
4. Espace étudiant
5. Créer le premier administrateur
0. Quitter
Votre choix : 2

--- Connexion enseignant ---
Email : claire.martin@ecole.example
Mot de passe : ********
Bienvenue, Claire MARTIN.

--- Espace enseignant ---
1. Mes informations (matière, classes et étudiants)
2. Mes examens
3. Créer un examen pour une de mes classes
4. Ajouter une note
0. Se déconnecter
Votre choix : 1
ID Enseignant : 1, Nom : Claire MARTIN, Email : claire.martin@ecole.example
ID Matière : 1, Nom : Programmation Orientée Objet
ID Classe : 1, Nom : 3IIR G3
Étudiants de 3IIR G3 :
  [3] Inès LEROY
  [1] Lucas DUPONT
[...]
Votre choix : 4
ID de l'examen : 1
ID de l'étudiant : 3
Note (/20) : 14,5
Note ajoutée : ID Note : 3, Note : 14.50/20, Étudiant : 3, Examen : 1
[...]
--- Connexion parent ---
Email : jean.dupont@example.com
Mot de passe : ********
Bienvenue, Jean DUPONT.
[...]
Votre choix : 1
Résultats de vos enfants :
Enfant : Lucas DUPONT, Examen : Contrôle de P.O.O, Matière : Programmation Orientée Objet, Note : 15.50/20
[...]
--- Connexion administrateur ---
Email : admin@ecole.example
Mot de passe : ********
Bienvenue, Admin Démo.
[...]
Votre choix : 14
ID de la classe : 1
=== Moyennes de la classe 3IIR G3 ===
Inès LEROY : 14.50/20 (1 note(s))
Lucas DUPONT : 15.50/20 (1 note(s))
[...]
Votre choix : 0
Au revoir.
```

## Tests

```bash
# Tests unitaires seuls (aucune base nécessaire)
ctest --test-dir build -L unit --output-on-failure

# Tous les tests : il faut une base PostgreSQL où l'utilisateur peut créer un schéma
export PG_DB_HOST=localhost PG_DB_PORT=5433 PG_DB_NAME=school PG_DB_USER=school PG_DB_PASSWORD=...
ctest --test-dir build --output-on-failure
```

- **30 tests unitaires** : dates (années bissextiles, formats), conversions strictes qui remplacent `atoi`/`stoi`,
  notes, e-mails, configuration (variables absentes, port invalide), hachage Argon2id, saisies de la console.
- **17 tests d'intégration** (GoogleTest + PostgreSQL) : injection SQL stockée comme simple texte, empreintes en base et
  jamais affichées, contrainte anti mot de passe en clair, authentification, unicité des e-mails, règles des examens
  et des notes, transaction de création d'examen, moyennes par classe, cloisonnement des résultats entre parents,
  données de démonstration, échec de connexion.
- **1 test de bout en bout** (`tests/e2e/scenario_menu.sh`) : un scénario complet joué dans le menu (création de comptes,
  assignations, examen, notes, consultation par le parent et l'étudiant, moyennes, tentatives refusées), puis
  vérification de la sortie et de l'état de la base avec `psql`.

Chaque test d'intégration travaille dans un schéma temporaire supprimé à la fin : les tables existantes ne sont pas
touchées. Sans variables `PG_DB_*`, ces tests sont ignorés ; avec `SCHOOL_REQUIRE_DB=1` (en CI) ils échouent.
La CI GitHub Actions compile et lance les 48 tests deux fois : en build normal et avec AddressSanitizer + UBSan.

## Sécurité

- **Toutes les requêtes passent par `PQexecParams`** avec des paramètres `$1, $2...` : aucune saisie n'est concaténée
  dans le SQL. Les seuls textes SQL choisis dynamiquement sont des constantes du programme (selon le type de compte).
- **Mots de passe hachés avec libsodium** (`crypto_pwhash_str`, Argon2id, sel aléatoire, paramètres « interactifs »),
  vérifiés en temps constant, jamais stockés dans les objets ni affichés ; saisie masquée dans un terminal ;
  8 caractères minimum. Pour un e-mail inconnu, une vérification factice est quand même calculée, afin que le temps de
  réponse ne révèle pas si le compte existe.
- Connexion par `PQconnectdbParams` (pas de chaîne de connexion construite à la main), `host` et port configurables,
  `PG_DB_SSLMODE` disponible, aucun identifiant dans le code ; arrêt propre si la connexion échoue.
- Chaque `PGresult` est libéré automatiquement (RAII) ; chaque statut libpq est vérifié et les erreurs remontent avec
  leur code SQLSTATE ; les conversions de valeurs sont vérifiées.
- Contraintes en base : e-mails et noms de classe/matière uniques, clés étrangères, note entre 0 et 20,
  une note par étudiant et par examen, empreintes Argon2 obligatoires.
- Docker Compose : mot de passe exigé à l'exécution (aucun par défaut), port publié sur 127.0.0.1 seulement.

## Limites connues

- Application console mono-utilisateur, sans sessions réseau : la « connexion » d'un rôle n'a de sens que localement.
- Pas de modification ni de suppression des classes, matières, comptes, examens et notes (seule la suppression
  d'un administrateur existe, comme dans la version d'origine), ni de réinitialisation de mot de passe.
- Aucun audit automatique de CVE pour les dépendances C/C++ : libpq et libsodium viennent des paquets de la
  distribution (mis à jour par `apt`), GoogleTest est épinglé par version et SHA-256.
- Testé sous Linux (Ubuntu 24.04, GCC 13) uniquement.

## Origine du projet

Projet d'école (cycle ingénieur, module C++ et bases de données, janvier 2025), écrit à l'origine sous Visual Studio
dans un seul fichier `SchoolManagementSystem.cpp`.

### Ce que j'ai ajouté / corrigé

- Le programme ne compilait pas (30 variables redéclarées dans `main`) : `main` est remplacé par un menu interactif par rôle.
- Découpage en `include/` et `src/`, build CMake, sources converties de Windows-1252 en UTF-8.
- Injections SQL corrigées : toutes les requêtes en `PQexecParams` (elles concaténaient les saisies).
- Mots de passe hachés en Argon2id avec libsodium (ils étaient stockés en clair et affichés par `Admin::Affichage`).
- `getenv` non vérifié (comportement indéfini si une variable manquait), `hostaddr` et port 5000 en dur remplacés par
  une configuration validée ; arrêt propre si la connexion échoue (le programme continuait avec une connexion invalide).
- Statuts libpq et conversions (`atoi`, `stoi`) vérifiés ; `PGresult` libérés par RAII ; plantage corrigé sur un étudiant
  sans parent ; création d'examen rendue atomique (transaction) ; moyenne « pas de notes » corrigée ; moyennes de classe
  limitées aux examens de la classe.
- `sql/schema.sql` (contraintes d'unicité, clés étrangères, CHECK) et `sql/seed_demo.sql` (données fictives).
- Tests unitaires, d'intégration et de bout en bout ; CI GitHub Actions avec PostgreSQL et sanitizers ; Docker Compose.
- Historique Git nettoyé : les données de démonstration d'origine contenaient de vrais noms et une date de naissance,
  remplacés par des valeurs fictives dans tous les commits.
