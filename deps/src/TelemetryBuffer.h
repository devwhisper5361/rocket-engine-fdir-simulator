/**
 * @file TelemetryBuffer.h
 * @brief Thread-safe bounded telemetry buffer
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef TELEMETRY_BUFFER_H
#define TELEMETRY_BUFFER_H

#include "ChronoAliases.h"

#include <algorithm>
#include <deque>
#include <mutex>
#include <optional>
#include <ranges>
#include <shared_mutex>

namespace fdirsim::common {

    /**
     * @brief Forces template type to contain a timestamp
     */
    template<typename T>
    concept HasTimestamp = requires(const T& t) {
        { t.timestamp } -> std::convertible_to<TimePoint>;
    };

    /**
     * @brief Thread-safe circular bufer for storing telemetry data.
     * @tparam T Message type with timestamp.
     */
    template<typename T>
    class TelemetryBuffer
    {
      public:
        /**
         * @brief Constructs buffer with a size limit
         * @param maxEntries Maximum size of the buffer
         */
        explicit TelemetryBuffer(std::size_t maxEntries)
            : m_maxEntries(maxEntries)
        {
        }

        /**
         * @brief Pshes a new message to buffer
         * @param message Message to push
         */
        void push(T message)
        {
            std::unique_lock lock(m_logMutex);
            m_log.emplace_back(std::move(message));

            if (m_log.size() > m_maxEntries) { m_log.pop_front(); }
        }

        /**
         * @brief Returns entries newer than given timestamp
         * @param tp The timestamp for reference
         * @return Matching entries in timestamp ascending order.
         */
        std::vector<T> getSince(TimePoint tp) const
        {
            std::vector<T> result;
            result.reserve(m_log.size());

            std::shared_lock lock(m_logMutex);

            for (const auto& msg : std::views::reverse(m_log)) {
                if (msg.timestamp > tp) {
                    result.emplace_back(msg);
                } else {
                    break;
                }
            }

            std::reverse(result.begin(), result.end());

            return result;
        }

        /**
         * @brief Returns newest entry
         * @return Newest message pushed or nullopt if empty.
         */
        std::optional<T> getLastEntry() const
        {
            std::shared_lock lock(m_logMutex);
            if (m_log.empty()) { return std::nullopt; }
            return m_log.back();
        }

      private:
        const std::size_t m_maxEntries;
        std::deque<T> m_log;
        mutable std::shared_mutex m_logMutex;
    };

}

#endif // TELEMETRY_BUFFER_H