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
// In Debug mode: all ranks can print to stdout and use per-rank files
// In Release mode: only root rank prints to stdout by default
// Use --log-per-rank runtime option to override these defaults
#ifdef NDEBUG
#define ROOT_ONLY true
#else
#define ROOT_ONLY false
#endif

namespace specfem {

class Context;
class LoggerOptions;
class LogStream;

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
 * @class LogStream
 * @brief Stream-style logging proxy for convenient message construction
 * 
 * LogStream enables stream-style logging syntax like:
 * @code
 * Logger::info << "Value: " << 42 << " " << 3.14 << std::endl;
 * @endcode
 * 
 * The stream accumulates content and flushes to the logger when:
 * - std::endl or std::flush is used
 * - The stream object is destroyed
 * 
 * @note LogStream instances are managed by the Logger class
 * @note Not copyable, only movable
 */
class LogStream {
public:
    /**
     * @brief Construct a log stream for a specific log level
     * @param level The log level for messages from this stream
     * @param root_only Whether to only log from the root rank
     */
    LogStream(LogLevel level, bool root_only);
    
    /**
     * @brief Destructor flushes any remaining content
     */
    ~LogStream();
    
    // Non-copyable
    LogStream(const LogStream&) = delete;
    LogStream& operator=(const LogStream&) = delete;
    
    // Movable
    LogStream(LogStream&& other) noexcept;
    LogStream& operator=(LogStream&& other) noexcept;
    
    /**
     * @brief Stream insertion operator for any type
     * @tparam T Type that can be streamed to std::ostream
     * @param value Value to append to the stream
     * @return Reference to this stream for chaining
     */
    template <typename T>
    LogStream& operator<<(const T& value) {
        if (active_) {
            buffer_ << value;
        }
        return *this;
    }
    
    /**
     * @brief Stream manipulator support (e.g., std::endl, std::flush)
     * @param manip Stream manipulator function
     * @return Reference to this stream for chaining
     */
    LogStream& operator<<(std::ostream& (*manip)(std::ostream&));
    
private:
    LogLevel level_;                ///< Log level for this stream
    bool root_only_;                ///< Whether to only log from root rank
    std::ostringstream buffer_;     ///< Accumulates streamed content
    bool active_;                   ///< Whether this stream is active
    
    /**
     * @brief Flush accumulated content to the logger
     */
    void flush();
    
    friend class Logger;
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
 * - Release mode (default): `[SF++][LEVEL]: message`
 * - Debug mode or --log-per-rank=true: `[SF++][LEVEL][>RANK<]: message`
 *
 * Behavior by Build Type:
 * - **Debug Mode**:
 *   - File logging: Always creates per-rank files for all ranks
 *   - Auto-flush: Always enabled
 *   - Stdout: All ranks print by default (can be disabled with --log-per-rank=false)
 *   - Format: Shows rank numbers
 *
 * - **Release Mode**:
 *   - File logging: Single file (rank 0 only) by default
 *   - Auto-flush: Disabled by default (can be enabled with set_log_file)
 *   - Stdout: Only rank 0 prints by default (can be enabled for all with --log-per-rank=true)
 *   - Format: Hides rank numbers by default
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
     * The file will be automatically closed when the Logger is finalized (Context destructor).
     *
     * IMPORTANT: Once a log file is set, it cannot be changed. Subsequent calls to
     * set_log_file() will emit a warning and be ignored. The logger will remain in
     * file mode until Logger::finalize() is called (via Context destructor).
     *
     * In Debug mode: Always creates per-rank files (ignores per_rank parameter unless overridden by CLI)
     * In Release mode: Single file written by rank 0 only (unless overridden by CLI or per_rank=true)
     *
     * @param filename Base filename for the log file (extension .txt added automatically)
     *                 Per-rank files: filename.rank00000.txt, filename.rank00001.txt, etc.
     *                 Single file: filename.txt
     *                 Cannot be empty - will exit with error code 1
     * @param per_rank If true, creates separate files per rank (overridden in Debug mode)
     * @param auto_flush_override If true, forces auto-flush in Release builds
     *                           (Debug builds always auto-flush)
     *
     * @throws std::runtime_error if file cannot be opened
     * @note Exits with error code 1 if called with empty filename
     * @note Emits warning and returns early if log file already set (no-op)
     */
    static void set_log_file(const std::string& filename, bool per_rank = false, bool auto_flush_override = false);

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
     * @brief Apply command-line options to override Logger settings
     *
     * This method applies logger configuration from command-line arguments.
     * Command-line options take PRIORITY over programmatic settings (e.g., from
     * config files or direct set_log_file() calls).
     *
     * This should be called BEFORE any other Logger configuration methods to
     * ensure command-line options take precedence. However, only the options
     * actually provided on the command line will override defaults.
     *
     * @param options Parsed command-line options from LoggerOptions::parse()
     *
     * Example:
     * @code
     * specfem::Context context(argc, argv);
     * auto options = specfem::LoggerOptions::parse(argc, argv);
     * specfem::Logger::apply_options(options);  // CLI options override everything
     * // Now any set_log_file() calls will be ignored if --log-file was provided
     * @endcode
     */
    static void apply_options(const LoggerOptions& options);

    /**
     * @brief Log a trace-level message
     * 
     * Trace messages are for detailed debugging information, typically used for
     * following program flow or variable values. Filtered out by default.
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs
     *                  In Debug mode or --log-per-rank=true: parameter is respected
     *                  (Ignored for file output - follows file strategy)
     */
    static void trace(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for trace-level logging
     * @return LogStream object for stream-style logging (default: root only in Release, all ranks in Debug)
     * 
     * Example:
     * @code
     * Logger::trace_stream() << "Value: " << x << std::endl;
     * Logger::trace_stream(false) << "From all ranks" << std::endl;
     * @endcode
     */
    static LogStream trace_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Log a debug-level message
     * 
     * Debug messages are for development and troubleshooting information.
     * Filtered out by default (minimum level is INFO).
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
     */
    static void debug(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for debug-level logging
     * @return LogStream object for stream-style logging
     */
    static LogStream debug_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Log an info-level message
     * 
     * Info messages are for general informational output. This is the default
     * minimum log level.
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
     */
    static void info(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for info-level logging
     * @return LogStream object for stream-style logging
     * 
     * Example:
     * @code
     * Logger::info_stream() << "Processing item " << i << " of " << total << std::endl;
     * Logger::info_stream(false) << "From all ranks" << std::endl;
     * @endcode
     */
    static LogStream info_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Log a warning-level message
     * 
     * Warning messages indicate potential issues that don't prevent execution
     * but may lead to unexpected behavior.
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
     */
    static void warning(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for warning-level logging
     * @return LogStream object for stream-style logging
     */
    static LogStream warning_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Log an error-level message
     * 
     * Error messages indicate failures or problems that affect functionality.
     * Errors are written to stderr when outputting to terminal.
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
     */
    static void error(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for error-level logging
     * @return LogStream object for stream-style logging
     */
    static LogStream error_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Log a critical-level message
     * 
     * Critical messages indicate severe errors requiring immediate attention.
     * Written to stderr when outputting to terminal.
     * 
     * @param message Message to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
     */
    static void critical(const std::string& message, bool root_only = ROOT_ONLY);
    
    /**
     * @brief Get a stream for critical-level logging
     * @return LogStream object for stream-style logging
     */
    static LogStream critical_stream(bool root_only = ROOT_ONLY);

    /**
     * @brief Generic log function with automatic type conversion
     * 
     * Convenience function that converts any printable type to string and logs
     * at INFO level. Provided for backward compatibility.
     * 
     * @tparam T Type that can be streamed to std::ostream
     * @param message Value to log
     * @param root_only In Release mode (default): if true, only rank 0 logs. In Debug or --log-per-rank=true: parameter respected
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

    /**
     * @struct LogConfig
     * @brief Encapsulates all logger configuration state
     */
    struct LogConfig {
        std::ofstream log_file;          ///< Output file stream for file logging
        std::string base_filename;       ///< Base filename for log files
        bool logging_enabled = false;    ///< True when file logging is active
        bool per_rank_logging = false;   ///< True when using per-rank files
        bool auto_flush = false;         ///< True to flush after each message
        LogLevel min_log_level = LogLevel::INFO;  ///< Minimum level to log (default: INFO)

        // CLI override flags - these track if values were set via command line
        bool cli_log_file_set = false;       ///< True if --log-file was provided
        bool cli_per_rank_set = false;       ///< True if --log-per-rank was provided
        bool cli_auto_flush_set = false;     ///< True if --log-auto-flush was provided
        bool cli_log_level_set = false;      ///< True if --log-level was provided

        // CLI override values - stored when CLI options are applied
        std::string cli_log_file;            ///< CLI-specified log file
        bool cli_per_rank = false;           ///< CLI-specified per-rank setting
        bool cli_auto_flush = false;         ///< CLI-specified auto-flush setting
        LogLevel cli_log_level = LogLevel::INFO;  ///< CLI-specified log level
    };

    static Context* context_ptr_;        ///< Non-owning pointer to Context
    static LogConfig config_;            ///< Logger configuration state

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
    friend class LogStream;
};

} // namespace specfem
