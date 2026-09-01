/**
 * @file EngineController.cpp
 * @brief Data processor for chamber pressure and turbopump sensor components
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "components/controller/EngineController.h"

#include "ChronoAliases.h"
#include "Logger.h"
#include "TelemetryBuffer.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <map>
#include <vector>

namespace fdirsim::fsw {

    namespace {
        using namespace std::chrono_literals;
        constexpr auto controlTickPeriod = 20ms;  ///< Controller cycle period.
        constexpr double staleThreshold = 1.0;    ///< Turbopump data considered stale after 1 second.
        constexpr double pressureTolerance = 2.0; ///< Allowed deviation from the voted pressure, in bar.
    }

    EngineController::EngineController(const uint8_t id,
                                       common::TelemetryBuffer<ChamberPressureSensor::PressureData>& pressureBuffer,
                                       common::TelemetryBuffer<TurbopumpSensor::TurbopumpData>& turbopumpBuffer,
                                       common::Logger& logger)
        : Component(controlTickPeriod)
        , m_id(id)
        , m_pressureBuffer(pressureBuffer)
        , m_turbopumpBuffer(turbopumpBuffer)
        , m_logger(logger)
        , m_lastReadTime(common::Clock::now())
    {
    }

    uint8_t EngineController::getId() const noexcept
    {
        return m_id;
    }

    void EngineController::tick()
    {
        processPressureData();
        processTurbopumpData();
    }

    void EngineController::logMessage(std::string_view msg)
    {
        m_logger.log(std::format("{} {}", common::Logger::getTimeStamp(), msg));
    }

    void EngineController::processPressureData()
    {
        const auto samples = m_pressureBuffer.getSince(m_lastReadTime);

        if (samples.empty()) {
            logMessage("[Controller] No data available from chamber pressure transducers!");
            m_isPressureDataValid.store(false);
            return;
        }

        m_lastReadTime = samples.back().timestamp;

        // Keep only the newest sample from each transducer so every source gets one vote.
        std::map<uint8_t, double> latestPerSensor;
        for (const auto& s : samples) { latestPerSensor[s.sensorId] = s.pressureBar; }

        std::vector<double> votes;
        votes.reserve(latestPerSensor.size());
        for (const auto& [sensorId, pressure] : latestPerSensor) { votes.push_back(pressure); }

        // Mid-value select: with three healthy sources this rejects a single outlier
        // outright, and it degrades to an average of two and then a passthrough of one.
        std::sort(votes.begin(), votes.end());
        const double voted =
            votes.size() % 2 == 1 ? votes[votes.size() / 2] : (votes[votes.size() / 2 - 1] + votes[votes.size() / 2]) / 2.0;

        for (const auto& [sensorId, pressure] : latestPerSensor) {
            if (std::abs(pressure - voted) > pressureTolerance) {
                logMessage(std::format("[Controller] CPT{} disagrees: reads {:.2f} bar against voted {:.2f} bar", sensorId,
                                       pressure, voted));
            }
        }

        m_isPressureDataValid.store(true);

        logMessage(std::format("[Controller] ChamberPressure={:.3f} bar (voted from {} of 3 transducers)", voted, votes.size()));
    }

    void EngineController::processTurbopumpData()
    {
        const auto lastEntry = m_turbopumpBuffer.getLastEntry();

        if (!lastEntry) {
            m_isTurbopumpDataValid.store(false);
            logMessage("[Controller] No data available from turbopump sensors!");
            return;
        }

        const auto now = common::Clock::now();
        const auto stale = std::chrono::duration<double>(now - lastEntry->timestamp).count() > staleThreshold;

        m_isTurbopumpDataValid.store(!stale);

        logMessage(std::format("[Controller] ShaftSpeed={:.0f} rpm, InletPressure={:.2f} bar, "
                               "OutletPressure={:.2f} bar, Stale={}",
                               lastEntry->state.shaftSpeedRpm, lastEntry->state.inletPressureBar,
                               lastEntry->state.outletPressureBar, stale ? "true" : "false"));
    }

    bool EngineController::isOutputValid() const
    {
        return m_isPressureDataValid.load() || m_isTurbopumpDataValid.load();
    }

}
