/**
 * @file EngineController.h
 * @brief Data processor for chamber pressure and turbopump sensor components
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "ChronoAliases.h"
#include "components/Component.h"
#include "components/pressure/ChamberPressureSensor.h"
#include "components/turbopump/TurbopumpSensor.h"
#include "Logger.h"
#include "TelemetryBuffer.h"

#include <atomic>
#include <cstdint>

namespace fdirsim::fsw {

    /**
     * @brief Processes chamber pressure and turbopump sensor data and raises alarms if needed
     */
    class EngineController : public Component
    {
      public:
        /**
         * @brief Constructs controller for sensor data.
         * @param id Controller instance ID.
         * @param pressureBuffer Chamber pressure telemetry buffer
         * @param turbopumpBuffer Turbopump telemetry buffer
         * @param logger Logger to log messages in a logger file
         */
        EngineController(const uint8_t id, common::TelemetryBuffer<ChamberPressureSensor::PressureData>& pressureBuffer,
                         common::TelemetryBuffer<TurbopumpSensor::TurbopumpData>& turbopumpBuffer, common::Logger& logger);

        /**
         * @brief Getter for controller ID.
         * @return Component ID.
         */
        uint8_t getId() const noexcept override;

        /**
         * @brief Indicates whether the controller currently has valid output
         * @details The output is considered valid if at least one data source
         * (chamber pressure or turbopump) is producing valid data.
         * @return @c true if controller output is valid, @c false otherwise.
         */
        [[nodiscard]] bool isOutputValid() const;

      protected:
        /**
         * @brief Processes new sensor data and raises alarms if needed.
         */
        void tick() override;

      private:
        /**
         * @brief Processes chamber pressure samples and votes on the chamber pressure.
         * @details Takes the newest sample from each transducer and applies a mid-value
         *          select, so a single transducer reading off nominal cannot drag the
         *          controller output with it the way an average would. Any transducer
         *          deviating from the voted value by more than the allowed tolerance is
         *          reported.
         */
        void processPressureData();

        /**
         * @brief Processes turbopump samples and logs pump state and flags stale data.
         */
        void processTurbopumpData();

        /**
         * @brief Logs a message with timestamp to logger file
         * @param msg Message for logging
         */
        void logMessage(std::string_view msg);

        uint8_t m_id;
        common::TelemetryBuffer<ChamberPressureSensor::PressureData>& m_pressureBuffer;
        common::TelemetryBuffer<TurbopumpSensor::TurbopumpData>& m_turbopumpBuffer;
        common::Logger& m_logger;
        common::TimePoint m_lastReadTime;
        std::atomic<bool> m_isPressureDataValid{true};
        std::atomic<bool> m_isTurbopumpDataValid{true};
    };
}

#endif
