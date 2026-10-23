#include "school/saisie.hpp"

#include <gtest/gtest.h>

TEST(Saisie, Trim) {
    EXPECT_EQ(school::trim("  abc \t\r\n"), "abc");
    EXPECT_EQ(school::trim(""), "");
    EXPECT_EQ(school::trim("   "), "");
}

TEST(Saisie, ParseIntStrict) {
    EXPECT_EQ(school::parse_int("42"), 42);
    EXPECT_EQ(school::parse_int(" 42 "), 42);
    EXPECT_EQ(school::parse_int("-3"), -3);
    EXPECT_EQ(school::parse_int("+7"), 7);
    EXPECT_FALSE(school::parse_int(""));
    EXPECT_FALSE(school::parse_int("4a"));      // atoi("4a") renvoyait 4 sans erreur
    EXPECT_FALSE(school::parse_int("abc"));     // atoi("abc") renvoyait 0 sans erreur
    EXPECT_FALSE(school::parse_int("1.5"));
    EXPECT_FALSE(school::parse_int("-"));
    EXPECT_FALSE(school::parse_int("99999999999"));  // dépassement : stoi levait une exception non gérée
}

TEST(Saisie, ParseIdStrictementPositif) {
    EXPECT_EQ(school::parse_id("1"), 1);
    EXPECT_FALSE(school::parse_id("0"));
    EXPECT_FALSE(school::parse_id("-1"));
    EXPECT_FALSE(school::parse_id("1 OR 1=1"));
}

TEST(Saisie, ParseNote) {
    ASSERT_TRUE(school::parse_note("15"));
    EXPECT_DOUBLE_EQ(*school::parse_note("15"), 15.0);
    EXPECT_DOUBLE_EQ(*school::parse_note("15.5"), 15.5);
    EXPECT_DOUBLE_EQ(*school::parse_note("15,5"), 15.5);
    EXPECT_DOUBLE_EQ(*school::parse_note("0"), 0.0);
    EXPECT_DOUBLE_EQ(*school::parse_note("20.00"), 20.0);
    EXPECT_FALSE(school::parse_note("20.01"));
    EXPECT_FALSE(school::parse_note("-1"));
    EXPECT_FALSE(school::parse_note("21"));
    EXPECT_FALSE(school::parse_note("15.555"));
    EXPECT_FALSE(school::parse_note("1e1"));
    EXPECT_FALSE(school::parse_note("15."));
    EXPECT_FALSE(school::parse_note(".5"));
    EXPECT_FALSE(school::parse_note("1.2.3"));
    EXPECT_FALSE(school::parse_note("nan"));
    EXPECT_FALSE(school::parse_note(""));
}

TEST(Saisie, FormatNote) {
    EXPECT_EQ(school::format_note(15.5), "15.50");
    EXPECT_EQ(school::format_note(0.0), "0.00");
    EXPECT_EQ(school::format_note(20.0), "20.00");
}

TEST(Saisie, EmailValide) {
    EXPECT_TRUE(school::est_email_valide("lucas.dupont@example.com"));
    EXPECT_TRUE(school::est_email_valide("a@b.co"));
    EXPECT_FALSE(school::est_email_valide("sans-arobase.example.com"));
    EXPECT_FALSE(school::est_email_valide("@example.com"));
    EXPECT_FALSE(school::est_email_valide("a@@example.com"));
    EXPECT_FALSE(school::est_email_valide("a@example"));
    EXPECT_FALSE(school::est_email_valide("a@example."));
    EXPECT_FALSE(school::est_email_valide("a b@example.com"));
    EXPECT_FALSE(school::est_email_valide(std::string(250, 'a') + "@example.com"));
}

TEST(Saisie, TexteValide) {
    EXPECT_TRUE(school::est_texte_valide("3IIR G3", 100));
    EXPECT_TRUE(school::est_texte_valide("Inès LEROY", 100));  // UTF-8 accepté
    EXPECT_FALSE(school::est_texte_valide("   ", 100));
    EXPECT_FALSE(school::est_texte_valide("abc", 2));
    EXPECT_FALSE(school::est_texte_valide(std::string("a\x01" "b"), 100));
}
