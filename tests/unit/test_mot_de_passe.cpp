#include "school/mot_de_passe.hpp"

#include <gtest/gtest.h>

class MotDePasse : public ::testing::Test {
protected:
    static void SetUpTestSuite() { school::initialiser_crypto(); }
};

TEST_F(MotDePasse, EmpreinteArgon2id) {
    const std::string empreinte = school::hacher_mot_de_passe("Demo2026!");
    EXPECT_EQ(empreinte.rfind("$argon2id$", 0), 0u);
    EXPECT_EQ(empreinte.find("Demo2026!"), std::string::npos);
}

TEST_F(MotDePasse, VerificationCorrecteEtIncorrecte) {
    const std::string empreinte = school::hacher_mot_de_passe("Demo2026!");
    EXPECT_TRUE(school::verifier_mot_de_passe(empreinte, "Demo2026!"));
    EXPECT_FALSE(school::verifier_mot_de_passe(empreinte, "demo2026!"));
    EXPECT_FALSE(school::verifier_mot_de_passe(empreinte, ""));
}

TEST_F(MotDePasse, SelAleatoire) {
    EXPECT_NE(school::hacher_mot_de_passe("Demo2026!"), school::hacher_mot_de_passe("Demo2026!"));
}

TEST_F(MotDePasse, EmpreinteInvalideRefusee) {
    EXPECT_FALSE(school::verifier_mot_de_passe("", "Demo2026!"));
    EXPECT_FALSE(school::verifier_mot_de_passe("Demo2026!", "Demo2026!"));  // un mot de passe en clair n'est pas une empreinte
    EXPECT_FALSE(school::verifier_mot_de_passe(std::string(500, '$'), "x"));
}

TEST_F(MotDePasse, LongueurAcceptable) {
    EXPECT_FALSE(school::mot_de_passe_acceptable("1234567"));
    EXPECT_TRUE(school::mot_de_passe_acceptable("12345678"));
    EXPECT_TRUE(school::mot_de_passe_acceptable(std::string(128, 'a')));
    EXPECT_FALSE(school::mot_de_passe_acceptable(std::string(129, 'a')));
}
