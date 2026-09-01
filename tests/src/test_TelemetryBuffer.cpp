#include "ChronoAliases.h"
#include "TelemetryBuffer.h"

#include "gtest/gtest.h"
#include <thread>

using namespace fdirsim::common;

struct LogSample
{
    double val;
    TimePoint timestamp;
};

TEST(TelemetryBufferTest, PushAndGetLastEntry)
{
    TelemetryBuffer<LogSample> log(2);

    LogSample log1{10.0, Clock::now()};
    log.push(log1);
    LogSample log2{20.0, Clock::now()};
    log.push(log2);

    std::optional<LogSample> last = log.getLastEntry();
    ASSERT_TRUE(last.has_value());
    EXPECT_EQ(last->val, 20.0);
}

TEST(TelemetryBufferTest, GetSinceReturnsCorrectEntries)
{
    TelemetryBuffer<LogSample> log(3);

    auto t1 = Clock::now();
    log.push({1.0, t1});
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    auto t2 = Clock::now();
    log.push({2.0, t2});
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    auto t3 = Clock::now();
    log.push({3.0, t3});

    auto results = log.getSince(t1);
    ASSERT_EQ(results.size(), 2);
    EXPECT_EQ(results[0].val, 2.0);
    EXPECT_EQ(results[1].val, 3.0);
}

TEST(TelemetryBufferTest, CapacityLimitsOldestEntries)
{
    TelemetryBuffer<LogSample> log(3);

    auto now = Clock::now();
    log.push({1.0, now});
    log.push({2.0, now});
    log.push({3.0, now});
    log.push({4.0, now});

    auto last = log.getLastEntry();
    ASSERT_TRUE(last.has_value());
    EXPECT_EQ(last->val, 4.0);

    auto entries = log.getSince(now - std::chrono::seconds(10));
    EXPECT_EQ(entries.size(), 3);
}
