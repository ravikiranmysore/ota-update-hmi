#include <gtest/gtest.h>
#include "ota.h"

TEST(Ota, REQ01_NothingStartsWithoutApproval) {
    Vehicle v; advance(v);
    EXPECT_EQ(v.state, State::Available);
}
TEST(Ota, REQ02_ApprovedUpdateCompletes) {
    Vehicle v; ASSERT_TRUE(approve(v)); advance(v); advance(v);
    EXPECT_EQ(v.state, State::Done);
    EXPECT_EQ(v.version, 2);
}
TEST(Ota, REQ03_BlockedWhenMovingOrLowBatteryOrUnverified) {
    Vehicle a; a.moving = true;
    Vehicle b; b.battery = 49;
    Vehicle c; c.packageVerified = false;
    for (Vehicle* v : {&a, &b, &c}) {
        EXPECT_FALSE(approve(*v));
        EXPECT_FALSE(v->reason.empty());
    }
}
TEST(Ota, REQ04_ChecksAgainBeforeInstall) {
    Vehicle v; approve(v); v.moving = true; advance(v);
    EXPECT_EQ(v.state, State::Available);
}
TEST(Ota, REQ05_FailedInstallRollsBack) {
    Vehicle v; v.installFails = true; approve(v); advance(v); advance(v);
    EXPECT_EQ(v.state, State::RolledBack);
    EXPECT_EQ(v.version, 1);
}
TEST(Ota, REQ06_RejectedUpdateCannotStart) {
    Vehicle v; reject(v);
    EXPECT_FALSE(approve(v));
}
TEST(Ota, REQ07_FixedVehicleCanRetryAfterNewApproval) {
    Vehicle v; v.battery = 30;
    EXPECT_FALSE(approve(v));
    ASSERT_TRUE(fix(v));
    EXPECT_EQ(v.state, State::Available);
    EXPECT_TRUE(approve(v));
}
