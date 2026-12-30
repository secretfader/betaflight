/*
 * This file is part of Cleanflight and Betaflight.
 *
 * Cleanflight and Betaflight are free software. You can redistribute
 * this software and/or modify this software under the terms of the
 * GNU General Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * Cleanflight and Betaflight are distributed in the hope that they
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this software.
 *
 * If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdint.h>
#include <string.h>

extern "C" {
    #include "platform.h"
    #include "msp/msp_camera.h"
}

#include "gtest/gtest.h"

static const uint8_t hello[] = { 1, 2, 3 };

class CameraMailbox : public ::testing::Test {
protected:
    cameraRequest_t got;
    void SetUp() override { cameraMailboxReset(); }
    bool report(timeMs_t now, bool armed = false) {
        return cameraMailboxReport(hello, sizeof(hello), armed, now, &got);
    }
    bool ask(uint8_t id, timeMs_t now, bool armed = false) {
        const cameraRequest_t r = { id, 4, 1 };
        return cameraMailboxRequest(&r, armed, now);
    }
    uint8_t age(timeMs_t now, unsigned *length = nullptr) {
        const uint8_t *data;
        unsigned n;
        const uint8_t a = cameraMailboxStatus(&data, &n, now);
        if (length) *length = n;
        return a;
    }
};

TEST_F(CameraMailbox, NothingUntilABridgeReports)
{
    unsigned n = 9;
    EXPECT_EQ(255, age(100, &n));
    EXPECT_EQ(0u, n);
    EXPECT_FALSE(ask(7, 100));
}

TEST_F(CameraMailbox, ReportAgesAndIsForgotten)
{
    unsigned n;
    EXPECT_TRUE(report(1000));
    EXPECT_EQ(0, age(1000, &n));
    EXPECT_EQ(sizeof(hello), n);
    EXPECT_EQ(15, age(2500));
    EXPECT_EQ(199, age(20999));
    EXPECT_EQ(255, age(21000, &n));
    EXPECT_EQ(0u, n);
    EXPECT_FALSE(ask(7, 21000));
    // Still forgotten after the millisecond clock has gone all the way round.
    EXPECT_EQ(255, age(1000));
}

TEST_F(CameraMailbox, ReportSurvivesTheClockWrapping)
{
    EXPECT_TRUE(report(0xFFFFFF00u));
    EXPECT_EQ(5, age(0x000000F4u));
}

TEST_F(CameraMailbox, RequestIsHandedOutOnce)
{
    report(1000);
    EXPECT_EQ(0, got.id);
    EXPECT_TRUE(ask(7, 1100));
    report(1500);
    EXPECT_EQ(7, got.id);
    EXPECT_EQ(4, got.item);
    EXPECT_EQ(1, got.step);
    report(2000);
    EXPECT_EQ(0, got.id);
}

TEST_F(CameraMailbox, RepeatedRequestIsAcceptedButNotRepeated)
{
    report(1000);
    EXPECT_TRUE(ask(7, 1100));
    report(1500);
    EXPECT_TRUE(ask(7, 1600));
    report(2000);
    EXPECT_EQ(0, got.id);
    EXPECT_TRUE(ask(8, 2100));
    report(2500);
    EXPECT_EQ(8, got.id);
}

TEST_F(CameraMailbox, ArmedRefusesAndDropsWhatWasWaiting)
{
    report(1000);
    EXPECT_FALSE(ask(7, 1100, true));
    EXPECT_TRUE(ask(8, 1200));
    report(1300, true);
    EXPECT_EQ(0, got.id);
    report(1400, false);
    EXPECT_EQ(0, got.id);
}

TEST_F(CameraMailbox, OldRequestIsDropped)
{
    report(1000);
    EXPECT_TRUE(ask(7, 1100));
    report(6100);
    EXPECT_EQ(0, got.id);
}

TEST_F(CameraMailbox, BadSizesAndIdsAreRefused)
{
    uint8_t big[CAMERA_REPORT_MAX + 1] = { 0 };
    EXPECT_FALSE(cameraMailboxReport(big, sizeof(big), false, 0, &got));
    EXPECT_FALSE(cameraMailboxReport(big, 0, false, 0, &got));
    EXPECT_TRUE(cameraMailboxReport(big, CAMERA_REPORT_MAX, false, 0, &got));
    EXPECT_FALSE(ask(0, 10));
}
