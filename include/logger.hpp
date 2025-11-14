#pragma once

#include "mpi_wrapper.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file logger.hpp
 * @brief MPI-aware logging system with multiple log levels and flexible output options
 * 
 * This logger provides:
 * - Six log levels: TRACE, DEBUG, INFO, WARNING, ERROR, CRITICAL
 * - Colored terminal output (adapts to light/dark backgrounds)
 * - File output with per-rank or single-file options
 * - Dynamic switching between file and terminal output
 * - Compile-time control over multi-rank stdout behavior
 * - Build-type specific defaults (Debug vs Release)
 */

// By default, only root rank prints to stdout/stderr to prevent interleaved output
// In debug mode with log files: all ranks write to their own per-rank files
// Define SPECFEM_ENABLE_PER_RANK_STDOUT to allow all ranks to print to stdout (useful for debugging)
#ifdef SPECFEM_ENABLE_PER_RANK_STDOUT
#define ROOT_ONLY false
#else
#define ROOT_ONLY true
#endif

namespace specfem {

class Context;

/**
 * @enum LogLevel
 * @brief Enumeration of available log severity levels
 * 
 * Levels are ordered from least to most severe:
 * TRACE < DEBUG < INFO < WARNING < ERROR < CRITICAL
 * 
 * Setting a minimum log level will filter out all messages below that level.
 * Default minimum level is INFO.
 */
enum class LogLevel {
    TRACE,      ///< Detailed trace information for debugging
    DEBUG,      ///< Debug information for development
    INFO,       ///< Informational messages (default level)
    WARNING,    ///< Warning messages for potential issues
    ERROR,      ///< Error messages for failures
    CRITICAL    ///< Critical errors requiring immediate attention
};

/**
 * @class Logger
 * @brief Static logging class for MPI applications
 * 
 * The Logger provides a centralized, MPI-aware logging system that can output to
 * both terminal (with colors) and files. It automatically handles per-rank file
 * creation in debug mode and provides fine-grained control over which ranks output.
 * 
 * Key Features:
 * - **Log Levels**: Six levels with filtering support
 * - **Output Destinations**: Terminal (stdout/stderr) or files
 * - **Coloring**: ANSI colors for terminal output (disabled for files)
 * - **Per-Rank Files**: Automatic in Debug, optional in Release
 * - **Rank Control**: Configurable per-message or compile-time global
 * 
 * Output Format:
 * - Release without SPECFEM_ENABLE_PER_RANK_STDOUT: `[SF++][LEVEL]: message`
 * - Debug or with flag: `[SF++][LEVEL][>RANK<]: message`
 * 
 * Behavior by Build Type:
 * - **Debug Mode**:
 *   - File logging: Always creates per-rank files for all ranks
 *   - Auto-flush: Always enabled
 *   - Stdout: Only rank 0 by default (unless SPECFEM_ENABLE_PER_RANK_STDOUT=ON)
 * 
 * - **Release Mode**:
 *   - File logging: Single file (rank 0 only) by default
 *     - If SPECFEM_ENABLE_PER_RANK_STDOUT=ON: Creates per-rank files
 *   - Auto-flush: Disabled by default (can be enabled with set_log_file)
 *   - Stdout: Only rank 0 by default (unless SPECFEM_ENABLE_PER_RANK_STDOUT=ON)
 * 
 * Thread Safety: Not thread-safe. Designed for MPI rank-based parallelism.
 * 
 * @note Must be used within a Context scope. Context handles Logger initialization/finalization.
 * @note Friend class Context manages Logger lifecycle
 */
class Logger {
public:
    /**
     * @brief Set a log file for output redirection
     * 
     * When a log file is set, all subsequent log messages are written to the file
     * instead of the terminal. Colors are automatically disabled for file output.
     * 
     * In Debug mode: Always creates per-rank files (ignores per_rank parameter)
     * In Release mode: 
     *   - By default: Single file written by rank 0 only
     *   - With SPECFEM_ENABLE_PER_RANK_STDOUT=ON: Creates per-rank files
     * 
     * @param filename Base filename for the log file (extension .txt added automatically)
     *                 Per-rank files: filename.rank00000.txt, filename.rank00001.txt, etc.
     *                 Single file: filename.txt
     * @param per_rank If true, creates separate files per rank (overridden in Debug mode)
     * @param auto_flush_override If true, forces auto-flush in Release builds
     *                           (Debug builds always auto-flush)
     * 
     * @note Pass empty string to disable file logging
     * @throws std::runtime_error if file cannot be opened
     */
    static void set_log_file(const std::string& filename, bool per_rank = false, bool auto_flush_override = false);

    /**
     * @brief Disable file logging and return to terminal output
     * 
     * Closes any open log files and switches output back to stdout/stderr with colors.
     * This allows dynamic switching between file and terminal output during execution.
     */
    static void unset_log_file();

    /**
     * @brief Set the minimum log level for filtering
     * 
     * Only messages at or above this level will be logged. Messages below this
     * level are silently discarded. Default is LogLevel::INFO.
     * 
     * @param level Minimum log level to display
     * 
     * Example:
     * @code
     * Logger::set_log_level(LogLevel::WARNING);
     * Logger::info("Not shown");      // Filtered out
     * Logger::warning("Shown");        // Displayed
     * Logger::error("Shown");          // Displayed
     * @endcode
     */
    static void set_log_level(LogLevel level);

    /**
     * @brief Log a trace-level message
     * 
     * Trace messages are for detailed debugging information, typically used for
     * following program flow or variable values. Filtered out by default.
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     *                  If SPECFEM_ENABLE_PER_RANK_STDOUT=ON, parameter is respected
     *                  (Ignored for file output - follows file strategy)
     */
    static void trace(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Log a debug-level message
     * 
     * Debug messages are for development and troubleshooting information.
     * Filtered out by default (minimum level is INFO).
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    static void debug(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Log an info-level message
     * 
     * Info messages are for general informational output. This is the default
     * minimum log level.
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    static void info(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Log a warning-level message
     * 
     * Warning messages indicate potential issues that don't prevent execution
     * but may lead to unexpected behavior.
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    static void warning(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Log an error-level message
     * 
     * Error messages indicate failures or problems that affect functionality.
     * Errors are written to stderr when outputting to terminal.
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    static void error(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Log a critical-level message
     * 
     * Critical messages indicate severe errors requiring immediate attention.
     * Written to stderr when outputting to terminal.
     * 
     * @param message Message to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    static void critical(const std::string& message, bool root_only = ROOT_ONLY);

    /**
     * @brief Generic log function with automatic type conversion
     * 
     * Convenience function that converts any printable type to string and logs
     * at INFO level. Provided for backward compatibility.
     * 
     * @tparam T Type that can be streamed to std::ostream
     * @param message Value to log
     * @param root_only If true and SPECFEM_ENABLE_PER_RANK_STDOUT=OFF, only rank 0 logs
     */
    template <typename T>
    static void log(const T& message, bool root_only = ROOT_ONLY) {
        info(to_string(message), root_only);
    }

private:
    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    static Context* context_ptr_;        ///< Non-owning pointer to Context
    static std::ofstream log_file_;      ///< Output file stream for file logging
    static std::string base_filename_;   ///< Base filename for log files
    static bool logging_enabled_;        ///< True when file logging is active
    static bool per_rank_logging_;       ///< True when using per-rank files
    static bool auto_flush_;             ///< True to flush after each message
    static LogLevel min_log_level_;      ///< Minimum level to log (default: INFO)

    // ANSI color codes for terminal output
    static const char* COLOR_RESET;      ///< Reset to default
    static const char* COLOR_TRACE;      ///< Bright Black (Gray)
    static const char* COLOR_DEBUG;      ///< Bright Cyan
    static const char* COLOR_INFO;       ///< Default terminal color
    static const char* COLOR_WARNING;    ///< Bright Yellow
    static const char* COLOR_ERROR;      ///< Bright Red
    static const char* COLOR_CRITICAL;   ///< Bright Magenta

    /**
     * @brief Initialize Logger with Context (called by Context constructor)
     * @param context Non-owning pointer to Context instance
     */
    static void initialize(Context* context);

    /**
     * @brief Finalize Logger (called by Context destructor)
     */
    static void finalize();

    /**
     * @brief Open per-rank log file (internal use)
     */
    static void open_per_rank_log();
    
    /**
     * @brief Internal logging implementation
     * 
     * @param level Log level
     * @param message Message to log
     * @param root_only Rank filtering flag
     */
    static void log_internal(LogLevel level, const std::string& message, bool root_only);
    
    /**
     * @brief Format a log message with prefix and optional color
     * 
     * Formats messages as:
     * - With rank: `[SF++][LEVEL][>RANK<]: message`
     * - Without rank: `[SF++][LEVEL]: message`
     * 
     * Multi-line messages get the prefix on each line.
     * 
     * @param level Log level
     * @param message Message to format
     * @param use_color Whether to apply ANSI color codes
     * @return Formatted message string
     */
    static std::string format_message(LogLevel level, const std::string& message, bool use_color);
    
    /**
     * @brief Get string representation of log level
     * @param level Log level
     * @return Level name (e.g., "INFO", "WARNING")
     */
    static std::string get_level_name(LogLevel level);
    
    /**
     * @brief Get ANSI color code for log level
     * @param level Log level
     * @return ANSI color escape sequence
     */
    static const char* get_level_color(LogLevel level);
    
    /**
     * @brief Convert arbitrary type to string using stream operator
     * @tparam T Type with operator<<(std::ostream&)
     * @param value Value to convert
     * @return String representation
     */
    template <typename T>
    static std::string to_string(const T& value) {
        std::ostringstream oss;
        oss << value;
        return oss.str();
    }

    /**
     * @brief Verify Logger is used within Context scope
     * @throws Exits with error code 1 if Context not initialized
     */
    static void check_context() {
        if (context_ptr_ == nullptr) {
            std::cerr << "ERROR: Logger used outside Context scope" << std::endl;
            std::exit(1);
        }
    }

    friend class Context;
};

} // namespace specfem
