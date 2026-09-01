/**
 * @file FaultInjectingComponent.h
 * @brief Component that can inject faults
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef FAULT_INJECTING_SENSOR_H
#define FAULT_INJECTING_SENSOR_H

#include "ChronoAliases.h"
#include "Component.h"
#include "faults/FaultDefinitions.h"

namespace fdirsim::fsw {

    /**
     * @brief Component that can inject faults and trigger alarms.
     */
    class FaultInjectingComponent : public Component
    {
      public:
        /**
         * @brief Constructs a fault-injecting component.
         * @param period Tick period.
         * @param faultEvent Optional fault event definition.
         */
        FaultInjectingComponent(common::DurationMs period, std::optional<faults::FaultEvent> faultEvent = std::nullopt);

        /**
         * @brief Default destructor.
         */
        ~FaultInjectingComponent() override = default;

      private:
        /**
         * @brief Periodic execution with fault injection handling.
         * @param st Stop token to terminate loop.
         */
        void run(std::stop_token st) override final;

        /**
         * @brief Checks if current time is within the fault event window.
         * @return True if inside fault window, false otherwise.
         */
        bool isWithinFaultWindow() const;

        std::optional<faults::FaultEvent> m_faultEvent;
        common::TimePoint m_startTime;
    };

}

#endif