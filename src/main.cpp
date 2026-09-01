/**
 * @file main.cpp
 * @brief Application entry point for the sensor simulation
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "components/controller/EngineController.h"
#include "components/fdir/Fdir.h"
#include "components/pressure/ChamberPressureSensor.h"
#include "components/turbopump/TurbopumpSensor.h"
#include "faults/FaultDefinitions.h"
#include "Logger.h"
#include "TelemetryBuffer.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string_view>
#include <thread>

using namespace fdirsim;

namespace {
    inline constexpr size_t pressureCompsSize = 3;                 ///< number of chamber pressure transducers
    inline constexpr size_t turbopumpCompsSize = 2;                ///< number of turbopump sensors
    inline constexpr size_t telemtryBufferSize = 10000;            ///< Max telemetry entries
    inline constexpr auto simDuration = std::chrono::seconds(12); ///< Simulated engine burn duration
    inline constexpr std::array<uint8_t, 3> pressureIds{11, 12, 13};
    inline constexpr std::array<uint8_t, 2> turbopumpIds{21, 22};
    inline constexpr uint8_t controllerId = 31;
    inline constexpr uint8_t fdirId = 41;

    /**
     * @brief Creates log file path under results/logs with timestamped filename.
     * @return Path to log file.
     */
    inline auto makeLogFilePath()
    {
        std::filesystem::path logDir = std::filesystem::current_path() / "results" / "logs";
        try {
            std::filesystem::create_directories(logDir);
        } catch (const std::exception& e) {
            std::cerr << "Failed to create log directories: " << e.what() << "\n";
        }
        return logDir / (common::Logger::getTimeStamp() + ".log");
    }

    /**
     * @brief Helper to start and stop all simulation components.
     */
    struct SimulationRunner
    {
        std::vector<std::shared_ptr<fsw::ChamberPressureSensor>>& transducers;
        std::vector<std::shared_ptr<fsw::TurbopumpSensor>>& turbopumps;
        std::shared_ptr<fsw::EngineController> controller;
        std::shared_ptr<fsw::FDIR> fdir;

        void start()
        {
            for (auto& transducer : transducers) transducer->start();
            for (auto& t : turbopumps) t->start();
            controller->start();
            fdir->start();
        }
        void stop()
        {
            fdir->stop();
            controller->stop();
            for (auto& t : turbopumps) t->stop();
            for (auto& transducer : transducers) transducer->stop();
        }
    };
}

/**
 * @brief Simulation entry point.
 * @param argc Argument count.
 * @param argv Argument values.
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error.
 */
int main(int argc, char* argv[])
{
    try {
        common::Logger logger(makeLogFilePath());

        fsw::faults::initializePressureFaultEvents();  // fills pressureFaultEvents
        fsw::faults::initializeTurbopumpFaultEvents(); // fills turbopumpFaultEvents

        std::vector<fsw::faults::FaultEvent> selectedPressureFaults;
        std::vector<fsw::faults::FaultEvent> selectedTurbopumpFaults;

        if (argc >= 3) {
            std::string_view sensorStr = argv[1];
            int32_t mapIndex = std::stoi(argv[2]);

            if (sensorStr == "pressure") {
                auto it = fsw::faults::pressureFaultEvents.find(mapIndex);
                if (it != fsw::faults::pressureFaultEvents.end()) { selectedPressureFaults = it->second; }
            } else if (sensorStr == "turbopump") {
                auto it = fsw::faults::turbopumpFaultEvents.find(mapIndex);
                if (it != fsw::faults::turbopumpFaultEvents.end()) { selectedTurbopumpFaults = it->second; }
            } else {
                std::cerr << "Unknown sensor type: " << sensorStr << "\n";
                return 1;
            }
        }

        // Chamber pressure transducer setup
        common::TelemetryBuffer<fsw::ChamberPressureSensor::PressureData> pressureBuffer(telemtryBufferSize);
        std::vector<std::shared_ptr<fsw::ChamberPressureSensor>> pressureComps;

        for (size_t i = 0; i < pressureCompsSize; ++i) {
            std::optional<fsw::faults::FaultEvent> fault;
            if (i < selectedPressureFaults.size()) { fault = selectedPressureFaults[i]; }
            pressureComps.push_back(std::make_unique<fsw::ChamberPressureSensor>(pressureIds[i], pressureBuffer, fault));
        }

        // Turbopump sensor setup
        common::TelemetryBuffer<fsw::TurbopumpSensor::TurbopumpData> turbopumpBuffer(telemtryBufferSize);
        std::vector<std::shared_ptr<fsw::TurbopumpSensor>> turbopumpComps;

        for (size_t i = 0; i < turbopumpCompsSize; ++i) {
            std::optional<fsw::faults::FaultEvent> fault;
            if (i < selectedTurbopumpFaults.size()) { fault = selectedTurbopumpFaults[i]; }
            turbopumpComps.push_back(std::make_unique<fsw::TurbopumpSensor>(turbopumpIds[i], turbopumpBuffer, fault));
        }

        // Controller setup
        std::shared_ptr<fsw::EngineController> controller =
            std::make_shared<fsw::EngineController>(controllerId, pressureBuffer, turbopumpBuffer, logger);

        std::shared_ptr<fsw::FDIR> fdir = std::make_shared<fsw::FDIR>(fdirId, logger, pressureComps, turbopumpComps, controller);

        SimulationRunner runner{pressureComps, turbopumpComps, controller, fdir};

        runner.start();

        std::this_thread::sleep_for(simDuration);

        runner.stop();

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
