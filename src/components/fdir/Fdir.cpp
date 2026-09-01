/**
 * @file Fdir.cpp
 * @brief Periodically checks pressure transducers, turbopump sensors and controller for faults.
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "Fdir.h"

#include <chrono>
#include <format>
#include <string>

namespace fdirsim::fsw {

    FDIR::FDIR(const uint8_t id, common::Logger& logger,
               const std::vector<std::shared_ptr<fsw::ChamberPressureSensor>>& transducers,
               const std::vector<std::shared_ptr<fsw::TurbopumpSensor>>& turbopumps,
               const std::shared_ptr<EngineController>& controller, uint8_t sensorMissThreshold,
               common::DurationMs fdirTickPeriod)
        : Component(fdirTickPeriod)
        , m_id(id)
        , m_logger(logger)
        , m_transducers(transducers)
        , m_turbopumps(turbopumps)
        , m_controller(controller)
        , m_sensorMissThreshold(sensorMissThreshold)
    {
    }

    uint8_t FDIR::getId() const noexcept
    {
        return m_id;
    }

    void FDIR::tick()
    {
        checkSensors();
        checkController();
    }

    void FDIR::updateAlarm(const std::string& componentID, bool active, const std::string& msg)
    {
        bool& wasActive = m_latchedAlarms[componentID];

        if (active == wasActive) { return; }

        wasActive = active;

        constexpr std::string_view tag = "[FDIR]";
        const std::string_view transition = active ? "ALARM RAISED!!!" : "ALARM CLEARED";
        const std::string_view detail = active ? std::string_view(msg) : std::string_view("back to nominal");

        m_logger.log(std::format("{} {} {} {} {}", common::Logger::getTimeStamp(), tag, transition, componentID, detail));
    }

    void FDIR::checkSensors()
    {
        auto now = common::Clock::now();

        for (auto& transducer : m_transducers) {
            if (!transducer) continue;
            auto dt = std::chrono::duration_cast<common::DurationMs>(now - transducer->getLastTick());
            const bool missed = dt.count() >= transducer->getNominalInterval().count() * m_sensorMissThreshold;
            updateAlarm("CPT" + std::to_string(transducer->getId()), missed, "missed 3 consecutive nominal ticks");
        }

        for (auto& turbopump : m_turbopumps) {
            if (!turbopump) continue;
            auto dt = std::chrono::duration_cast<common::DurationMs>(now - turbopump->getLastTick());
            const bool missed = dt.count() >= turbopump->getNominalInterval().count() * m_sensorMissThreshold;
            updateAlarm("TPS" + std::to_string(turbopump->getId()), missed, "missed 3 consecutive nominal ticks");
        }
    }

    void FDIR::checkController()
    {
        if (!m_controller) { return; }

        updateAlarm("Controller", !m_controller->isOutputValid(), "output is invalid");
    }

} // namespace fdirsim::fsw
