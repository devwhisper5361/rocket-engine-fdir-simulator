/**
 * @file FaultInjectingComponent.cpp
 * @brief Component that can inject faults
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "FaultInjectingComponent.h"

#include "ChronoAliases.h"
#include "components/Component.h"

#include <ctime>
#include <thread>

namespace fdirsim::fsw {

    FaultInjectingComponent::FaultInjectingComponent(common::DurationMs period, std::optional<faults::FaultEvent> faultEvent)
        : Component(period)
        , m_faultEvent(faultEvent)
        , m_startTime(std::chrono::steady_clock::now())
    {
    }

    void FaultInjectingComponent::run(std::stop_token st)
    {
        auto nextWakeUp = common::Clock::now();

        while (!st.stop_requested()) {
            nextWakeUp += period();

            if (!isWithinFaultWindow()) { tick(); }

            std::this_thread::sleep_until(nextWakeUp);
        }
    }

    bool FaultInjectingComponent::isWithinFaultWindow() const
    {
        if (!m_faultEvent.has_value()) { return false; }

        auto now = common::Clock::now();
        auto elapsed = duration_cast<common::DurationMs>(now - m_startTime);

        return elapsed >= m_faultEvent->startOffset && elapsed <= (m_faultEvent->startOffset + m_faultEvent->duration);
    }

}