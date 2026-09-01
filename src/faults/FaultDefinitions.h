/**
 * @file FaultDefinitions.h
 * @brief Fault configurations for ingestion
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef FAULT_DEFINITIONS_H
#define FAULT_DEFINITIONS_H

#include "ChronoAliases.h"

#include <map>
#include <vector>

namespace fdirsim::fsw::faults {

    using namespace std::chrono_literals;

    /**
     * @brief Supported fault types.
     * @note Implemented only Drop type, can be extended to other types like Delay and so on.
     */
    enum class FaultType
    {
        Drop,
        Delay
    };

    /**
     * @brief Fault event info.
     */
    struct FaultEvent
    {
        common::DurationMs startOffset; ///< Start time of the fault event.
        common::DurationMs duration;    ///< Fault duration.
        FaultType type;                 ///< Type of fault (Drop/Delay)
    };

    /**
     * @brief Chamber pressure transducer fault events map.
     */
    inline std::map<int32_t, std::vector<FaultEvent>> pressureFaultEvents;

    /**
     * @brief Initializes chamber pressure transducer fault events.
     * @details Defines three fault injections for the simulated transducer components:
     *          - CPT 1: Drops data from 2000 ms for 20000 ms (until end of 12 s simulation).
     *          - CPT 2: Drops data from 4000 ms for 20000 ms.
     *          - CPT 3: Drops data from 6000 ms for 20000 ms.
     *          This simulates "Failure case where all transducers drop out one after each other",
     *          exhausting the triple redundancy and finally starving the controller.
     */
    inline void initializePressureFaultEvents()
    {
        pressureFaultEvents[0] = {
            {2000ms, 20000ms, FaultType::Drop},
            {4000ms, 20000ms, FaultType::Drop},
            {6000ms, 20000ms, FaultType::Drop},
        };
    }

    /**
     * @brief Turbopump sensor fault events map.
     */
    inline std::map<int32_t, std::vector<FaultEvent>> turbopumpFaultEvents;

    /**
     * @brief Initializes turbopump sensor fault events.
     * @details Defines fault injections for each simulated turbopump sensor instance:
     *          - Campaign 0:
     *              - TPS 1: Drops data for 400 ms starting at 2000 ms
     *              - TPS 2: Drops data for 400 ms starting at 2000 ms
     *          - Campaign 1:
     *              - TPS 1: Drops data for 20,000 ms starting at 2000 ms
     *              - TPS 2: Drops data for 20,000 ms starting at 2000 ms
     *          This simulates failure cases with both short and long turbopump sensor dropouts.
     */
    inline void initializeTurbopumpFaultEvents()
    {
        turbopumpFaultEvents[0] = {
            {2000ms, 400ms, FaultType::Drop},
            {2000ms, 400ms, FaultType::Drop},
        };

        turbopumpFaultEvents[1] = {
            {2000ms, 20000ms, FaultType::Drop},
            {2000ms, 20000ms, FaultType::Drop},
        };
    }

}

#endif
