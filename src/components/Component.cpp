/**
 * @file Component.cpp
 * @brief Base class for components with threaded execution
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#include "Component.h"

#include "ChronoAliases.h"

#include <ctime>

namespace fdirsim::fsw {

    Component::Component(common::DurationMs period)
        : m_period(period)
    {
    }

    Component::~Component()
    {
        stop();
    }

    void Component::start()
    {
        m_thread = std::jthread(&Component::run, this);
    }

    void Component::stop()
    {
        if (m_thread.joinable()) {
            m_thread.request_stop();
            m_thread.join();
        }
    }

    void Component::run(std::stop_token st)
    {
        auto nextWakeUp = common::Clock::now();

        while (!st.stop_requested()) {
            nextWakeUp += m_period;
            tick();
            std::this_thread::sleep_until(nextWakeUp);
        }
    }

    common::DurationMs Component::period() const noexcept
    {
        return m_period;
    }

}