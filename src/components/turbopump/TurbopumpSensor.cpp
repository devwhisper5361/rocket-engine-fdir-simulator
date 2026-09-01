/**
 * @file TurbopumpSensor.cpp
 * @brief Turbopump sensor generating timestamped shaft speed and pressure data at 25Hz
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "TurbopumpSensor.h"

#include <cstdint>

namespace fdirsim::fsw {

    namespace {
        using namespace std::chrono_literals;
        constexpr auto turbopumpTickPeriod = 40ms; // 25Hz
    }

    TurbopumpSensor::TurbopumpSensor(const uint8_t id, common::TelemetryBuffer<TurbopumpData>& turbopumpBuffer,
                                     std::optional<faults::FaultEvent> faultEvent)
        : FaultInjectingComponent(common::DurationMs(turbopumpTickPeriod), faultEvent)
        , m_id(id)
        , m_rng(std::random_device{}())
        , m_distSpeed(0.0, 45.0)
        , m_distInlet(0.0, 0.02)
        , m_distOutlet(0.0, 0.35)
        , m_turbopumpBuffer(turbopumpBuffer)
    {
    }

    void TurbopumpSensor::tick()
    {
        auto now = common::Clock::now();
        PumpState state = generatePumpState();

        TurbopumpData sample{now, state};
        m_turbopumpBuffer.push(sample);

        m_lastTickTime.store(common::Clock::now());
    }

    PumpState TurbopumpSensor::generatePumpState()
    {
        constexpr double baseSpeedRpm = 36000.0; // nominal shaft speed
        constexpr double baseInletBar = 3.5;     // nominal inlet pressure
        constexpr double baseOutletBar = 95.0;   // nominal discharge pressure

        // base operating point + small noise
        double speed = baseSpeedRpm + m_distSpeed(m_rng);
        double inlet = baseInletBar + m_distInlet(m_rng);
        double outlet = baseOutletBar + m_distOutlet(m_rng);

        return PumpState{speed, inlet, outlet};
    }

    uint8_t TurbopumpSensor::getId() const noexcept
    {
        return m_id;
    }

    common::TimePoint TurbopumpSensor::getLastTick() const
    {
        return m_lastTickTime.load();
    }

    common::DurationMs TurbopumpSensor::getNominalInterval() const
    {
        return turbopumpTickPeriod;
    }
}
