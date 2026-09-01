/**
 * @file Component.h
 * @brief Base class for components with threaded execution
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef COMPONENT_H
#define COMPONENT_H

#include "ChronoAliases.h"

#include <thread>

namespace fdirsim::fsw {

    /**
     * @brief Base class for periodic components.
     */
    class Component
    {
      public:
        /**
         * @brief Constructs a component with a fixed period.
         * @param period Tick period in milliseconds.
         */
        explicit Component(common::DurationMs period);

        /**
         * @brief Stops component thread on destruction.
         */
        virtual ~Component();

        /**
         * @brief Starts the component thread.
         */
        void start();

        /**
         * @brief Stops the component thread.
         */
        void stop();

        /**
         * @brief Getter for instance ID.
         * @return Component ID.
         */
        [[nodiscard]] virtual uint8_t getId() const noexcept = 0;

      protected:
        /**
         * @brief Performs a single periodic update.
         * @note Must be implemented by derived classes.
         */
        virtual void tick() = 0;

        /**
         * @brief Returns the component tick period.
         * @return Tick period in milliseconds.
         */
        [[nodiscard]] common::DurationMs period() const noexcept;

      private:
        /**
         * @brief Periodic execution loop calling tick().
         * @param st Stop token to terminate loop.
         */
        virtual void run(std::stop_token st);

        common::DurationMs m_period;
        std::jthread m_thread;
    };

}

#endif