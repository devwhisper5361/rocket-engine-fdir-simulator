/**
 * @file TurbopumpSensor.h
 * @brief Turbopump sensor generating timestamped shaft speed and pressure data at 25Hz
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef TURBOPUMP_SENSOR_H
#define TURBOPUMP_SENSOR_H

#include "ChronoAliases.h"
#include "components/FaultInjectingComponent.h"
#include "faults/FaultDefinitions.h"
#include "TelemetryBuffer.h"

#include <cstdint>
#include <random>

namespace fdirsim::fsw {

    /**
     * @brief Turbopump operating state.
     */
    struct PumpState
    {
        double shaftSpeedRpm;     ///< Shaft speed in revolutions per minute
        double inletPressureBar;  ///< Pump inlet pressure in bar
        double outletPressureBar; ///< Pump discharge pressure in bar
    };

    /**
     * @brief Turbopump sensor generating shaft speed and pressure data
     */
    class TurbopumpSensor : public FaultInjectingComponent
    {
      public:
        /**
         * @brief Turbopump sensor sample.
         */
        struct TurbopumpData
        {
            common::TimePoint timestamp;
            PumpState state;
        };

        /**
         * @brief Constructs turbopump sensor component.
         * @param id Sensor instance ID.
         * @param turbopumpBuffer Telemetry buffer.
         * @param faultEvent Optional fault injection.
         */
        TurbopumpSensor(const uint8_t id, common::TelemetryBuffer<TurbopumpData>& turbopumpBuffer,
                        std::optional<faults::FaultEvent> faultEvent = std::nullopt);

        /**
         * @brief Getter for sensor instance ID.
         * @return Component ID.
         */
        uint8_t getId() const noexcept override;

        /**
         * @brief Returns timestamp for last successful tick.
         * @details Used by FDIR to detect missed measurement intervals.
         * @return Timestamp for the last tick execution
         */
        common::TimePoint getLastTick() const;

        /**
         * @brief Returns the nominal sensor measurement interval.
         * @details Used by FDIR to know expected cycle period.
         * @return Nominal tick period in milliseconds.
         */
        common::DurationMs getNominalInterval() const;

      private:
        /**
         * @brief Generates and logs a turbopump sample data.
         */
        void tick() override;

#ifdef UNIT_TEST
      public:
        void testTick() { tick(); }
#endif

        /**
         * @brief Generates simulated pump state with noise.
         * @return Simulated turbopump state.
         */
        [[nodiscard]] PumpState generatePumpState();

        uint8_t m_id;
        std::default_random_engine m_rng;
        std::normal_distribution<double> m_distSpeed;
        std::normal_distribution<double> m_distInlet;
        std::normal_distribution<double> m_distOutlet;
        common::TelemetryBuffer<TurbopumpData>& m_turbopumpBuffer;
        std::atomic<common::TimePoint> m_lastTickTime;
    };
}

#endif
