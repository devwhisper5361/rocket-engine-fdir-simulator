#include "components/pressure/ChamberPressureSensor.h"
#include "TelemetryBuffer.h"

#include <gtest/gtest.h>
#include <thread>

using namespace fdirsim::fsw;
using namespace fdirsim::common;

TEST(ChamberPressureSensorTest, TickPushesDataToBuffer)
{
    TelemetryBuffer<ChamberPressureSensor::PressureData> pressureBuffer(10);
    auto last = pressureBuffer.getLastEntry();
    ASSERT_TRUE(!last.has_value());

    ChamberPressureSensor transducer(11, pressureBuffer);

    transducer.testTick();

    last = pressureBuffer.getLastEntry();
    ASSERT_TRUE(last.has_value());
}

TEST(ChamberPressureSensorTest, GeneratedValueWithinExpectedRange)
{
    TelemetryBuffer<ChamberPressureSensor::PressureData> pressureBuffer(10);
    ChamberPressureSensor transducer(11, pressureBuffer);

    transducer.testTick();

    auto last = pressureBuffer.getLastEntry();
    ASSERT_TRUE(last.has_value());

    auto value = last->pressureBar;

    EXPECT_TRUE(std::isfinite(value));

    // Chamber pressure must be physical and must not exceed the nominal
    // steady state plus oscillation and noise margin.
    EXPECT_GE(value, -1.0);
    EXPECT_LE(value, 70.0);
}

TEST(ChamberPressureSensorTest, SampleCarriesPublishingSensorId)
{
    TelemetryBuffer<ChamberPressureSensor::PressureData> pressureBuffer(10);
    ChamberPressureSensor transducer(13, pressureBuffer);

    transducer.testTick();

    auto last = pressureBuffer.getLastEntry();
    ASSERT_TRUE(last.has_value());

    // The controller votes per source, so every sample must identify its transducer.
    EXPECT_EQ(last->sensorId, 13);
}

TEST(ChamberPressureSensorTest, TimestampIsMonotonic)
{
    TelemetryBuffer<ChamberPressureSensor::PressureData> pressureBuffer(10);
    ChamberPressureSensor transducer(11, pressureBuffer);

    transducer.testTick();
    auto first = pressureBuffer.getLastEntry();
    ASSERT_TRUE(first.has_value());

    // Small delay to ensure measurable difference
    std::this_thread::sleep_for(std::chrono::milliseconds(1));

    transducer.testTick();
    auto second = pressureBuffer.getLastEntry();
    ASSERT_TRUE(second.has_value());

    EXPECT_GT(second->timestamp, first->timestamp);
}
