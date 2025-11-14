#pragma once

#include "mpi_wrapper.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <string>
#include <vector>

#ifndef NDEBUG
#define ALLRANKS false  // Debug mode: all ranks print by default
#else
#define ALLRANKS true   // Release mode: only root prints by default
#endif

namespace specfem {

class Context;

/**
 * @brief Log level enumeration
 */
enum class LogLevel {
    TRACE,
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
public:
    /**
     * @brief Set a log file for output redirection
     * 
     * @param filename Path to the log file
     * @param per_rank If true, creates separate log files per rank (e.g., filename.rank00000)
     * @param auto_flush_override If true, forces auto-flush in Release builds (Debug builds always auto-flush)
     */
    static void set_log_file(const std::string& filename, bool per_rank = false, bool auto_flush_override = false);

    /**
     * @brief Disable file logging and send output to terminal instead
     */
    static void unset_log_file();

    /**
     * @brief Set the minimum log level
     * 
     * @param level Minimum log level to display
     */
    static void set_log_level(LogLevel level);

    /**
     * @brief Log functions for different levels
     */
    static void trace(const std::string& message, bool root_only = ALLRANKS);
    static void debug(const std::string& message, bool root_only = ALLRANKS);
    static void info(const std::string& message, bool root_only = ALLRANKS);
    static void warning(const std::string& message, bool root_only = ALLRANKS);
    static void error(const std::string& message, bool root_only = ALLRANKS);
    static void critical(const std::string& message, bool root_only = ALLRANKS);

    /**
     * @brief Generic log function (backward compatibility)
     */
    template <typename T>
    static void log(const T& message, bool root_only = ALLRANKS) {
        info(to_string(message), root_only);
    }

private:
    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    static Context* context_ptr_;
    static std::ofstream log_file_;
    static std::string base_filename_;
    static bool logging_enabled_;
    static bool per_rank_logging_;
    static bool auto_flush_;
    static LogLevel min_log_level_;

    // ANSI color codes
    static const char* COLOR_RESET;
    static const char* COLOR_TRACE;
    static const char* COLOR_DEBUG;
    static const char* COLOR_INFO;
    static const char* COLOR_WARNING;
    static const char* COLOR_ERROR;
    static const char* COLOR_CRITICAL;

    static void initialize(Context* context);
    static void finalize();
    static void open_per_rank_log();
    
    /**
     * @brief Internal logging function
     * 
     * @param level Log level
     * @param message Message to log
     * @param root_only If true, only log from rank 0
     */
    static void log_internal(LogLevel level, const std::string& message, bool root_only);
    
    /**
     * @brief Format a log message with prefix
     * 
     * @param level Log level
     * @param message Message to format
     * @param use_color Whether to use color codes
     * @return Formatted message
     */
    static std::string format_message(LogLevel level, const std::string& message, bool use_color);
    
    /**
     * @brief Get log level name
     */
    static std::string get_level_name(LogLevel level);
    
    /**
     * @brief Get color code for log level
     */
    static const char* get_level_color(LogLevel level);
    
    /**
     * @brief Convert arbitrary type to string
     */
    template <typename T>
    static std::string to_string(const T& value) {
        std::ostringstream oss;
        oss << value;
        return oss.str();
    }

    static void check_context() {
        if (context_ptr_ == nullptr) {
            std::cerr << "ERROR: Logger used outside Context scope" << std::endl;
            std::exit(1);
        }
    }

    friend class Context;
};

} // namespace specfem
