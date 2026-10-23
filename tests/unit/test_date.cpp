#include "school/date.hpp"

#include <gtest/gtest.h>

using school::Date;

TEST(Date, AnneesBissextiles) {
    EXPECT_TRUE(school::est_bissextile(2024));
    EXPECT_TRUE(school::est_bissextile(2000));
    EXPECT_FALSE(school::est_bissextile(1900));
    EXPECT_FALSE(school::est_bissextile(2025));
}

TEST(Date, JoursDansLeMois) {
    EXPECT_EQ(school::jours_dans_mois(1, 2025), 31);
    EXPECT_EQ(school::jours_dans_mois(4, 2025), 30);
    EXPECT_EQ(school::jours_dans_mois(2, 2024), 29);
    EXPECT_EQ(school::jours_dans_mois(2, 2025), 28);
    EXPECT_EQ(school::jours_dans_mois(13, 2025), 0);
}

TEST(Date, ParseDateFrValide) {
    EXPECT_EQ(school::parse_date_fr("30/01/2025"), (Date{30, 1, 2025}));
    EXPECT_EQ(school::parse_date_fr("3/4/2010"), (Date{3, 4, 2010}));
    EXPECT_EQ(school::parse_date_fr("29/02/2024"), (Date{29, 2, 2024}));
}

TEST(Date, ParseDateFrInvalide) {
    EXPECT_FALSE(school::parse_date_fr(""));
    EXPECT_FALSE(school::parse_date_fr("29/02/2025"));  // 2025 n'est pas bissextile
    EXPECT_FALSE(school::parse_date_fr("31/04/2025"));
    EXPECT_FALSE(school::parse_date_fr("00/01/2025"));
    EXPECT_FALSE(school::parse_date_fr("12/13/2025"));
    EXPECT_FALSE(school::parse_date_fr("12/12/25"));
    EXPECT_FALSE(school::parse_date_fr("12/12/2025x"));
    EXPECT_FALSE(school::parse_date_fr("1a/12/2025"));
    EXPECT_FALSE(school::parse_date_fr("12/12/2025/1"));
    EXPECT_FALSE(school::parse_date_fr("2025-01-30"));
    EXPECT_FALSE(school::parse_date_fr("01/01/1899"));  // hors de la plage 1900-2100
}

TEST(Date, ParseDateSql) {
    EXPECT_EQ(school::parse_date_sql("2025-01-30"), (Date{30, 1, 2025}));
    EXPECT_FALSE(school::parse_date_sql("2025-1-30"));
    EXPECT_FALSE(school::parse_date_sql("2025-02-30"));
    EXPECT_FALSE(school::parse_date_sql("30/01/2025"));
}

TEST(Date, Formatage) {
    const Date d{3, 4, 2010};
    EXPECT_EQ(school::to_sql(d), "2010-04-03");
    EXPECT_EQ(school::to_fr(d), "03/04/2010");
    EXPECT_EQ(school::parse_date_sql(school::to_sql(d)), d);
}

TEST(Date, Comparaison) {
    EXPECT_TRUE((Date{31, 12, 2024}) < (Date{1, 1, 2025}));
    EXPECT_TRUE((Date{1, 2, 2025}) < (Date{2, 2, 2025}));
    EXPECT_FALSE((Date{2, 2, 2025}) < (Date{2, 2, 2025}));
    EXPECT_TRUE(school::est_valide(school::aujourd_hui()));
}
