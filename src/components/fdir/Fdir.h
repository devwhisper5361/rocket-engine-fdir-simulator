/**
 * @file FDIR.h
 * @brief Periodically checks pressure transducers, turbopump sensors and controller for faults.
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef FDIR_H
#define FDIR_H

#include "ChronoAliases.h"
#include "components/Component.h"
#include "components/controller/EngineController.h"
#include "components/pressure/ChamberPressureSensor.h"
#include "components/turbopump/TurbopumpSensor.h"
#include "Logger.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fdirsim::fsw {

    /**
     * @class FDIR
     * @brief Monitors system components and reports detected faults.
     */
    class FDIR : public Component
    {
      public:
        /**
         * @brief Constructs the FDIR monitor
         * @param id FDIR instance ID
         * @param logger Logger used for reporting alarms
         * @param transducers List of chamber pressure transducers to monitor
         * @param turbopumps List of turbopump sensors to monitor
         * @param controller Controller component to monitor
         * @param sensorMissThreshold Number of consecutive missed ticks before alarm
         * @param fdirTickPeriod Cycle period
         */
        FDIR(const uint8_t id, common::Logger& logger,
             const std::vector<std::shared_ptr<fsw::ChamberPressureSensor>>& transducers,
             const std::vector<std::shared_ptr<fsw::TurbopumpSensor>>& turbopumps,
             const std::shared_ptr<EngineController>& controller, uint8_t sensorMissThreshold = 3,
             common::DurationMs fdirTickPeriod = common::DurationMs(10));

        /**
         * @brief Getter for FDIR ID.
         * @return Component ID.
         */
        uint8_t getId() const noexcept override;

      protected:
        /**
         * @brief Processes new sensor data and raises alarms if needed.
         */
        void tick() override;

      private:
        /**
         * @brief Updates a latched alarm for the given component.
         * @details The alarm is logged only when its state changes, so a condition that
         *          persists for thousands of cycles produces one RAISED entry and one
         *          CLEARED entry instead of one entry per cycle.
         * @param componentID Component the alarm belongs to.
         * @param active Whether the alarm condition currently holds.
         * @param msg Description of the condition.
         */
        void updateAlarm(const std::string& componentID, bool active, const std::string& msg);

        /**
         * @brief Monitors pressure transducers and turbopump sensors for missed ticks.
         */
        void checkSensors();

        /**
         * @brief Monitors controller whether output is valid
         */
        void checkController();

        uint8_t m_id;
        common::Logger& m_logger;
        std::vector<std::shared_ptr<fsw::ChamberPressureSensor>> m_transducers;
        std::vector<std::shared_ptr<fsw::TurbopumpSensor>> m_turbopumps;
        std::shared_ptr<EngineController> m_controller;
        uint8_t m_sensorMissThreshold;
        std::map<std::string, bool> m_latchedAlarms; ///< Current state of every alarm seen so far
    };

} // namespace fdirsim::fsw

#endif // FDIR_H
