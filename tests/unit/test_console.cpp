#include "school/console.hpp"

#include <gtest/gtest.h>

#include <sstream>

namespace {

struct ConsoleDeTest {
    explicit ConsoleDeTest(const std::string& saisie) : in(saisie), console(in, out, false) {}
    std::istringstream in;
    std::ostringstream out;
    school::Console console;
};

}  // namespace

TEST(Console, RedemandeUnIdentifiantInvalide) {
    ConsoleDeTest t("abc\n0\n-4\n7\n");
    EXPECT_EQ(t.console.lire_id("ID : "), 7);
    EXPECT_NE(t.out.str().find("Identifiant invalide"), std::string::npos);
}

TEST(Console, ChoixHorsBornes) {
    ConsoleDeTest t("9\n2\n");
    EXPECT_EQ(t.console.lire_choix("Choix : ", 0, 5), 2);
    EXPECT_NE(t.out.str().find("entre 0 et 5"), std::string::npos);
}

TEST(Console, NoteEtDate) {
    ConsoleDeTest t("25\n15,5\n31/02/2025\n28/02/2025\n");
    EXPECT_DOUBLE_EQ(t.console.lire_note("Note : "), 15.5);
    EXPECT_EQ(t.console.lire_date("Date : "), (school::Date{28, 2, 2025}));
}

TEST(Console, MotDePasseJamaisReaffiche) {
    ConsoleDeTest t("Secret2026!\n");
    EXPECT_EQ(t.console.lire_secret("Mot de passe : "), "Secret2026!");
    EXPECT_EQ(t.out.str().find("Secret2026!"), std::string::npos);
    EXPECT_NE(t.out.str().find("********"), std::string::npos);
}

TEST(Console, FinDeSaisie) {
    ConsoleDeTest t("");
    EXPECT_THROW(t.console.lire_ligne("Nom : "), school::FinDeSaisie);
}

TEST(Console, FinDeLigneWindows) {
    ConsoleDeTest t("Lucas DUPONT\r\n");
    EXPECT_EQ(t.console.lire_ligne("Nom : "), "Lucas DUPONT");
}

TEST(Console, Confirmation) {
    ConsoleDeTest t("o\nn\n\n");
    EXPECT_TRUE(t.console.confirmer("? "));
    EXPECT_FALSE(t.console.confirmer("? "));
    EXPECT_FALSE(t.console.confirmer("? "));
}
