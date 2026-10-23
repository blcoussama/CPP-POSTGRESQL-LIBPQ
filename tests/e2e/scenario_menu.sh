#!/usr/bin/env bash
# Test de bout en bout : joue un scénario complet dans le menu interactif de school_cli
# (administrateur -> enseignant -> parent -> étudiant) contre un vrai PostgreSQL, puis vérifie
# la sortie du programme et l'état de la base.
#
# Usage : scenario_menu.sh <chemin/vers/school_cli> <dossier sql/>
# Connexion : variables PG_DB_HOST, PG_DB_PORT, PG_DB_NAME, PG_DB_USER, PG_DB_PASSWORD.
# Le scénario s'exécute dans un schéma temporaire (e2e_<pid>) supprimé à la fin.
# Code de sortie 77 (= test ignoré par CTest) si la base n'est pas configurée, sauf si SCHOOL_REQUIRE_DB=1.

set -euo pipefail

CLI=${1:?chemin de school_cli attendu}
SQL_DIR=${2:?dossier sql attendu}

if [[ -z "${PG_DB_NAME:-}" || -z "${PG_DB_USER:-}" ]]; then
    if [[ "${SCHOOL_REQUIRE_DB:-0}" == "1" ]]; then
        echo "ÉCHEC : PG_DB_NAME et PG_DB_USER sont obligatoires (SCHOOL_REQUIRE_DB=1)." >&2
        exit 1
    fi
    echo "Test ignoré : PostgreSQL non configuré (PG_DB_NAME / PG_DB_USER)."
    exit 77
fi

# Les mêmes paramètres servent à psql (variables standard de libpq).
export PGHOST=${PG_DB_HOST:-localhost}
export PGPORT=${PG_DB_PORT:-5432}
export PGDATABASE=$PG_DB_NAME
export PGUSER=$PG_DB_USER
if [[ -n "${PG_DB_PASSWORD:-}" ]]; then
    export PGPASSWORD=$PG_DB_PASSWORD
fi

SCHEMA="e2e_$$_${RANDOM}"
SORTIE=$(mktemp)
nettoyer() {
    PGOPTIONS='' psql -q -v ON_ERROR_STOP=1 -c "DROP SCHEMA IF EXISTS ${SCHEMA} CASCADE" >/dev/null 2>&1 || true
    rm -f "$SORTIE"
}
trap nettoyer EXIT

psql -q -v ON_ERROR_STOP=1 -c "CREATE SCHEMA ${SCHEMA}" >/dev/null
# PGOPTIONS est lu par libpq : psql et school_cli travaillent tous deux dans le schéma temporaire.
export PGOPTIONS="-c search_path=${SCHEMA}"
psql -q -v ON_ERROR_STOP=1 -f "$SQL_DIR/schema.sql" -f "$SQL_DIR/seed_demo.sql" >/dev/null

echecs=0
attendre() {  # attendre "texte" : la sortie du programme doit contenir ce texte
    if grep -qF -- "$1" "$SORTIE"; then
        echo "  OK  $1"
    else
        echo "  KO  texte absent : $1"
        echecs=$((echecs + 1))
    fi
}
interdire() {  # interdire "texte" : la sortie ne doit jamais contenir ce texte
    if grep -qF -- "$1" "$SORTIE"; then
        echo "  KO  texte interdit présent : $1"
        echecs=$((echecs + 1))
    else
        echo "  OK  absent : $1"
    fi
}
sql() { psql -At -v ON_ERROR_STOP=1 -c "$1"; }

ADMIN_MDP='Demo2026!'
NOUVEAU_MDP='Secret2026!'
INJECTION="x'); DROP TABLE notes; --"

# Une ligne = une saisie. IDs : les données de démo occupent les IDs 1-2 (classes, matières,
# enseignants, parents) et 1-3 (étudiants) ; les créations ci-dessous obtiennent donc l'ID 3 (étudiant : 4).
{
    # --- Administrateur
    printf '%s\n' 1 admin@ecole.example "$ADMIN_MDP"
    printf '%s\n' 3 "5IIR G1"                                     # classe 3
    printf '%s\n' 4 "Bases de données"                            # matière 3
    printf '%s\n' 7 "Sophie LAMBERT" sophie.lambert@ecole.example "$NOUVEAU_MDP" "$NOUVEAU_MDP"   # enseignant 3
    printf '%s\n' 11 3 3                                          # matière 3 -> enseignant 3
    printf '%s\n' 12 3 3                                          # enseignant 3 -> classe 3
    printf '%s\n' 5 "Louis GARNIER" louis.garnier@example.com "$NOUVEAU_MDP" "$NOUVEAU_MDP"      # parent 3
    printf '%s\n' 6 "Nina GARNIER" nina.garnier@example.com "$NOUVEAU_MDP" "$NOUVEAU_MDP" 14/05/2009  # étudiant 4
    printf '%s\n' 9 4 3                                           # parent 3 -> étudiant 4
    printf '%s\n' 10 4 3                                          # étudiant 4 -> classe 3
    printf '%s\n' 3 "$INJECTION"                                  # tentative d'injection SQL
    printf '%s\n' 5 "Parent Doublon" LOUIS.GARNIER@example.com "$NOUVEAU_MDP" "$NOUVEAU_MDP"     # e-mail déjà pris
    printf '%s\n' 6 "Date Invalide" date.invalide@example.com "$NOUVEAU_MDP" "$NOUVEAU_MDP" 31/02/2009 01/01/2009
    printf '%s\n' 15 1 o                                          # auto-suppression refusée
    printf '%s\n' abc 0                                           # choix invalide puis déconnexion
    # --- Enseignant
    printf '%s\n' 2 sophie.lambert@ecole.example "$NOUVEAU_MDP"
    printf '%s\n' 3 3 "Contrôle SQL" "Jointures et agrégats" 20/03/2025    # examen 3
    printf '%s\n' 3 1 "Hors classe" "" 21/03/2025                 # classe non assignée
    printf '%s\n' 4 3 4 "16,5"                                    # note de Nina
    printf '%s\n' 4 3 4 12                                        # doublon refusé
    printf '%s\n' 4 3 1 12                                        # Lucas n'est pas dans la classe
    printf '%s\n' 2 0
    # --- Parent
    printf '%s\n' 3 louis.garnier@example.com "$NOUVEAU_MDP" 1 0
    # --- Étudiant
    printf '%s\n' 4 nina.garnier@example.com "$NOUVEAU_MDP" 1 0
    # --- Administrateur : moyennes
    printf '%s\n' 1 admin@ecole.example "$ADMIN_MDP" 14 3 0
    # --- Mauvais mot de passe
    printf '%s\n' 1 admin@ecole.example "mauvais-mot-de-passe"
    printf '%s\n' 0
} | "$CLI" >"$SORTIE" 2>&1 || { echo "school_cli a quitté avec une erreur :"; cat "$SORTIE"; exit 1; }

echo "Vérification de la sortie du programme :"
attendre 'Bienvenue, Admin Démo.'
attendre 'Classe "5IIR G1" créée avec l'"'"'ID 3.'
attendre 'Matière "Bases de données" créée avec l'"'"'ID 3.'
attendre 'Enseignant "Sophie LAMBERT" créé avec l'"'"'ID 3.'
attendre 'Matière assignée à l'"'"'enseignant.'
attendre 'Enseignant assigné à la classe.'
attendre 'Parent "Louis GARNIER" créé avec l'"'"'ID 3.'
attendre 'Étudiant "Nina GARNIER" créé avec l'"'"'ID 4.'
attendre 'Parent assigné à l'"'"'étudiant.'
attendre 'Étudiant assigné à la classe.'
attendre "Classe \"$INJECTION\" créée avec l'ID 4."
attendre 'Erreur : Un compte parent utilise déjà l'"'"'e-mail louis.garnier@example.com.'
attendre 'Date invalide : format JJ/MM/AAAA attendu'
attendre 'Étudiant "Date Invalide" créé avec l'"'"'ID 5.'
attendre 'Erreur : Vous ne pouvez pas supprimer votre propre compte administrateur.'
attendre 'Choix invalide : entrez un nombre entre 0 et 15.'
attendre '[SUCCÈS] Examen créé avec l'"'"'ID 3 : "Contrôle SQL"'
attendre 'Erreur : Vous n'"'"'êtes pas assigné à la classe 1.'
attendre 'Note ajoutée : ID Note : 3, Note : 16.50/20, Étudiant : 4, Examen : 3'
attendre 'Erreur : Cet étudiant a déjà une note pour cet examen.'
attendre 'Erreur : Cet étudiant n'"'"'est pas dans une classe participant à cet examen.'
attendre 'Enfant : Nina GARNIER, Examen : Contrôle SQL, Matière : Bases de données, Note : 16.50/20'
attendre 'Examen : Contrôle SQL (20/03/2025) - Matière : Bases de données - Note : 16.50/20'
attendre 'Moyenne : 16.50/20'
attendre '=== Moyennes de la classe 5IIR G1 ==='
attendre 'Nina GARNIER : 16.50/20 (1 note(s))'
attendre 'Identifiants incorrects.'
attendre 'Au revoir.'
interdire "$NOUVEAU_MDP"
interdire "$ADMIN_MDP"
interdire 'argon2'
interdire 'Erreur PostgreSQL'

echo "Vérification de l'état de la base :"
verifier() {  # verifier "description" "requête" "valeur attendue"
    local obtenu
    obtenu=$(sql "$2")
    if [[ "$obtenu" == "$3" ]]; then
        echo "  OK  $1"
    else
        echo "  KO  $1 : obtenu '$obtenu', attendu '$3'"
        echecs=$((echecs + 1))
    fi
}
verifier "la table notes existe toujours" "SELECT to_regclass('notes') IS NOT NULL" "t"
verifier "3 notes en base" "SELECT COUNT(*) FROM notes" "3"
verifier "nom injecté stocké tel quel" "SELECT COUNT(*) FROM classes WHERE nom = \$\$${INJECTION}\$\$" "1"
verifier "toutes les empreintes sont Argon2id" \
    "SELECT COUNT(*) FROM (SELECT mdp_hash FROM admins UNION ALL SELECT mdp_hash FROM parents
     UNION ALL SELECT mdp_hash FROM etudiants UNION ALL SELECT mdp_hash FROM enseignants) t
     WHERE mdp_hash NOT LIKE '\$argon2id\$%'" "0"
verifier "aucun mot de passe en clair" \
    "SELECT COUNT(*) FROM parents WHERE mdp_hash LIKE '%${NOUVEAU_MDP}%'" "0"

echo "Fin de saisie (Ctrl+D) et échec de connexion :"
printf '1\n' | "$CLI" >"$SORTIE" 2>&1
attendre 'Fin de la saisie : arrêt du programme.'
set +e
PG_DB_PORT=1 PG_DB_HOST=127.0.0.1 "$CLI" </dev/null >"$SORTIE" 2>&1
code=$?
set -e
attendre 'Échec de la connexion à PostgreSQL'
if [[ $code -eq 1 ]]; then echo "  OK  code de sortie 1"; else echo "  KO  code de sortie $code"; echecs=$((echecs + 1)); fi

if [[ $echecs -gt 0 ]]; then
    echo "ÉCHEC : $echecs vérification(s) en erreur."
    exit 1
fi
echo "Scénario de bout en bout réussi."
