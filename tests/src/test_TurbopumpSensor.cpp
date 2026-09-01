#include "ChronoAliases.h"
#include "components/turbopump/TurbopumpSensor.h"
#include "TelemetryBuffer.h"

#include <cmath>
#include <gtest/gtest.h>
#include <thread>

using namespace fdirsim::fsw;
using namespace fdirsim::common;

TEST(TurbopumpSensorTest, TickPushesDataToBuffer)
{
    TelemetryBuffer<TurbopumpSensor::TurbopumpData> turbopumpBuffer(10);
    TurbopumpSensor turbopump(21, turbopumpBuffer);

    turbopump.testTick();

    auto last = turbopumpBuffer.getLastEntry();
    ASSERT_TRUE(last.has_value());
}

TEST(TurbopumpSensorTest, PumpStateWithinValidBounds)
{
    TelemetryBuffer<TurbopumpSensor::TurbopumpData> turbopumpBuffer(10);
    TurbopumpSensor turbopump(21, turbopumpBuffer);

    turbopump.testTick();

    auto last = turbopumpBuffer.getLastEntry();
    ASSERT_TRUE(last.has_value());

    double speed = last->state.shaftSpeedRpm;
    double inlet = last->state.inletPressureBar;
    double outlet = last->state.outletPressureBar;

    EXPECT_TRUE(std::isfinite(speed));
    EXPECT_TRUE(std::isfinite(inlet));
    EXPECT_TRUE(std::isfinite(outlet));

    // Shaft speed must be positive and within the pump's mechanical limit.
    EXPECT_GT(speed, 0.0);
    EXPECT_LE(speed, 45000.0);

    // A pump must raise pressure across itself, never drop it.
    EXPECT_GT(outlet, inlet);
}

TEST(TurbopumpSensorTest, TimestampVariation)
{
    TelemetryBuffer<TurbopumpSensor::TurbopumpData> turbopumpBuffer(10);
    TurbopumpSensor turbopump(21, turbopumpBuffer);

    turbopump.testTick();
    auto first = turbopumpBuffer.getLastEntry();
    ASSERT_TRUE(first.has_value());

    std::this_thread::sleep_for(std::chrono::milliseconds(1));

    turbopump.testTick();
    auto second = turbopumpBuffer.getLastEntry();
    ASSERT_TRUE(second.has_value());

    EXPECT_GT(second->timestamp, first->timestamp);
}

TEST(TurbopumpSensorTest, MultipleTicksIncreaseBuffer)
{
    TelemetryBuffer<TurbopumpSensor::TurbopumpData> turbopumpBuffer(10);
    TurbopumpSensor turbopump(21, turbopumpBuffer);

    auto now = Clock::now();

    turbopump.testTick();
    turbopump.testTick();
    turbopump.testTick();

    auto entries = turbopumpBuffer.getSince(now);

    EXPECT_GE(entries.size(), 3);
}
