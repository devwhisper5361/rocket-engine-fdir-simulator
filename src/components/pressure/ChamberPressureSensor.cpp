/**
 * @file ChamberPressureSensor.cpp
 * @brief Chamber pressure transducer generating simulated combustion chamber pressure.
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "ChamberPressureSensor.h"

#include <numbers>

namespace fdirsim::fsw {

    namespace {
        using namespace std::chrono_literals;
        constexpr auto pressureTickPeriod = 5ms;        // 200Hz
        constexpr double nominalPressureBar = 65.0;     // steady state chamber pressure
        constexpr double ignitionRampSeconds = 0.8;     // time to reach steady state
        constexpr double oscillationAmplitude = 0.4;    // chamber oscillation in bar
        constexpr double oscillationFrequencyHz = 15.0; // chamber oscillation frequency
    }

    ChamberPressureSensor::ChamberPressureSensor(const uint8_t id, common::TelemetryBuffer<PressureData>& pressureBuffer,
                                                 std::optional<faults::FaultEvent> faultEvent)
        : FaultInjectingComponent(pressureTickPeriod, faultEvent)
        , m_id(id)
        , m_rng(std::random_device{}())
        , m_dist(0.0, 0.25)
        , m_startTime(common::Clock::now())
        , m_pressureBuffer(pressureBuffer)
    {
    }

    void ChamberPressureSensor::tick()
    {
        auto now = common::Clock::now();
        double t = std::chrono::duration<double>(now - m_startTime).count();

        const double signal = chamberPressureAt(t);
        PressureData sample{now, m_id, addNoiseToSignal(signal)};
        m_pressureBuffer.push(sample);

        m_lastTickTime.store(common::Clock::now());
    }

    double ChamberPressureSensor::chamberPressureAt(double t) const
    {
        if (t < ignitionRampSeconds) { return nominalPressureBar * (t / ignitionRampSeconds); }

        const double oscillation = oscillationAmplitude * std::sin(2.0 * std::numbers::pi * oscillationFrequencyHz * t);
        return nominalPressureBar + oscillation;
    }

    double ChamberPressureSensor::addNoiseToSignal(double signal)
    {
        double noise = m_dist(m_rng); // generate new random noise
        return signal + noise;
    }

    uint8_t ChamberPressureSensor::getId() const noexcept
    {
        return m_id;
    }

    common::TimePoint ChamberPressureSensor::getLastTick() const
    {
        return m_lastTickTime;
    }

    common::DurationMs ChamberPressureSensor::getNominalInterval() const
    {
        return pressureTickPeriod;
    }
}
