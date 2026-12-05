#include "C_HP.h"
#include <gtest/gtest.h>
TEST (Health, MaximumLimit) {
    C_HP hp;
    hp.SetHealth(150);
    EXPECT_EQ(hp.GetHealth(), 100);
}

TEST (Minimum, MiminmumLimit) {
    C_HP hp;
    hp.SetHealth(-20);
    EXPECT_EQ(hp.GetHealth(), 0);
}
TEST (Health, Value) {
    C_HP hp;
    hp.SetHealth(30);
    EXPECT_EQ(hp.GetHealth(), 30);
}
TEST (Health, UpdateValue ) {
    C_HP hp;
    hp.SetHealth(-20);
    hp.SetHealth(150);
    EXPECT_EQ(hp.GetHealth(), 100);
}