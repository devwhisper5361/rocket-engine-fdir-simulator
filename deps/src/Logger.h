/**
 * @file Logger.h
 * @brief Thread-safe file logger
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef FILE_LOGGER_H
#define FILE_LOGGER_H

#include "ChronoAliases.h"

#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>

namespace fdirsim::common {

    /**
     * @brief Simple thread-safe file logger.
     */
    class Logger
    {
      public:
        /**
         * @brief Opens log file in append mode.
         * @param filepath Log file path.
         * @throws std::runtime_error If file cannot be opened.
         */
        explicit Logger(const std::filesystem::path& filepath)
            : m_file(filepath, std::ios::app)
        {
            if (!m_file.is_open()) throw std::runtime_error(std::format("Failed to open log file {}", filepath.string()));
        }

        /**
         * @brief Closes log file.
         */
        virtual ~Logger()
        {
            if (m_file.is_open()) m_file.close();
        }

        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        /**
         * @brief Returns current timestamp in string format.
         * @details Truncated to millisecond precision so the formatted fractional
         *          part is exactly three digits.
         * @return Formatted timestamp
         */
        [[nodiscard]] static std::string getTimeStamp()
        {
            using namespace std::chrono;
            return std::format("{:%Y-%m-%d %H:%M:%S}", floor<milliseconds>(system_clock::now()));
        }

        /**
         * @brief Writes message to log file.
         * @param msg Massage to log.
         */
        virtual void log(std::string_view msg)
        {
            std::lock_guard lock(m_mutex);
            m_file << msg << '\n' << std::flush;
            ;
        }

      private:
        std::ofstream m_file;
        std::mutex m_mutex;
    };

} // namespace fdirsim::common

#endif // FILE_LOGGER_H