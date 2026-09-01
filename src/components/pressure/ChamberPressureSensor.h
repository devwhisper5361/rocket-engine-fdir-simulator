/**
 * @file ChamberPressureSensor.h
 * @brief Chamber pressure transducer generating simulated combustion chamber pressure.
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef CHAMBER_PRESSURE_SENSOR_H
#define CHAMBER_PRESSURE_SENSOR_H

#include "ChronoAliases.h"
#include "components/FaultInjectingComponent.h"
#include "faults/FaultDefinitions.h"
#include "TelemetryBuffer.h"

#include <atomic>
#include <cstdint>
#include <random>

namespace fdirsim::fsw {

    /**
     * @brief Chamber pressure transducer generating combustion chamber pressure data
     */
    class ChamberPressureSensor : public FaultInjectingComponent
    {
      public:
        /**
         * @brief Chamber pressure transducer sample.
         */
        struct PressureData
        {
            common::TimePoint timestamp;
            uint8_t sensorId;
            double pressureBar;
        };

        /**
         * @brief Constructs chamber pressure transducer component.
         * @param id Transducer instance ID.
         * @param pressureBuffer Output telemetry buffer.
         * @param faultEvent Optional fault injection.
         */
        ChamberPressureSensor(const uint8_t id, common::TelemetryBuffer<PressureData>& pressureBuffer,
                              std::optional<faults::FaultEvent> faultEvent = std::nullopt);

        /**
         * @brief Getter for transducer instance ID.
         * @return Component ID.
         */
        uint8_t getId() const noexcept override;

        /**
         * @brief Returns timestamp for last successful tick.
         * @details Used by FDIR to detect missed measurement intervals.
         * @return Timestamp for the last tick execution
         */
        [[nodiscard]] common::TimePoint getLastTick() const;

        /**
         * @brief Returns the nominal transducer measurement interval.
         * @details Used by FDIR to know expected cycle period.
         * @return Nominal tick period in milliseconds.
         */
        [[nodiscard]] common::DurationMs getNominalInterval() const;

      private:
        /**
         * @brief Generates and publishes a chamber pressure sample.
         */
        void tick() override;

#ifdef UNIT_TEST
      public:
        void testTick() { tick(); }
#endif

        /**
         * @brief Adds random noise to signal.
         * @param signal Input signal.
         * @return Noisy signal.
         */
        [[nodiscard]] double addNoiseToSignal(double signal);

        /**
         * @brief Computes nominal chamber pressure for a given burn time.
         * @param t Seconds since component construction.
         * @return Chamber pressure in bar.
         */
        [[nodiscard]] double chamberPressureAt(double t) const;

        uint8_t m_id;
        std::default_random_engine m_rng;
        std::normal_distribution<double> m_dist;
        common::TimePoint m_startTime;
        common::TelemetryBuffer<PressureData>& m_pressureBuffer;
        std::atomic<common::TimePoint> m_lastTickTime;
    };
}

#endif
