#include "logger.hpp"
#include "context.hpp"
#include <sstream>
#include <algorithm>

namespace specfem {

Context* Logger::context_ptr_ = nullptr;
std::ofstream Logger::log_file_;
std::string Logger::base_filename_;
bool Logger::logging_enabled_ = false;
bool Logger::per_rank_logging_ = false;
bool Logger::auto_flush_ = false;
LogLevel Logger::min_log_level_ = LogLevel::INFO;

// ANSI color codes
const char* Logger::COLOR_RESET = "\033[0m";
const char* Logger::COLOR_TRACE = "\033[37m";      // White
const char* Logger::COLOR_DEBUG = "\033[36m";      // Cyan
const char* Logger::COLOR_INFO = "\033[32m";       // Green
const char* Logger::COLOR_WARNING = "\033[33m";    // Yellow
const char* Logger::COLOR_ERROR = "\033[31m";      // Red
const char* Logger::COLOR_CRITICAL = "\033[35m";   // Magenta

void Logger::initialize(Context* context) {
    if (context_ptr_) {
        std::cerr << "ERROR: Logger already initialized" << std::endl;
        std::exit(1);
    }
    context_ptr_ = context;
}

void Logger::finalize() {
    if (log_file_.is_open()) {
        log_file_.close();
    }
    logging_enabled_ = false;
    per_rank_logging_ = false;
    context_ptr_ = nullptr;
}

void Logger::set_log_file(const std::string& filename, bool per_rank, bool auto_flush_override) {
    check_context();

    // If filename is empty, disable logging and return
    if (filename.empty()) {
        if (log_file_.is_open()) {
            log_file_.close();
        }
        logging_enabled_ = false;
        return;
    }

    // Close existing log file if open
    if (log_file_.is_open()) {
        log_file_.close();
    }

    base_filename_ = filename;
    
    // Auto-flush: always true in Debug builds, user-controlled in Release
#ifndef NDEBUG
    auto_flush_ = true;
    // Debug mode: always create per-rank files unless explicitly disabled
    if (!per_rank) {
        per_rank = true;
    }
#else
    auto_flush_ = auto_flush_override;
#endif

    per_rank_logging_ = per_rank;

    // Construct filename with rank suffix if per_rank is enabled
    std::string actual_filename = filename;

    if (per_rank) {
        std::ostringstream rank_str;
        rank_str << std::setfill('0') << std::setw(5) << MPI::MPI::rank;
        actual_filename += ".rank" + rank_str.str();
    } else {
        // If not per-rank, only rank 0 should open the log file
        if (MPI::MPI::rank != 0) {
            logging_enabled_ = false;
            return;
        }
    }

    actual_filename += ".txt";

    // Open file in truncate mode
    log_file_.open(actual_filename, std::ios::out | std::ios::trunc);

    if (!log_file_.is_open()) {
        throw std::runtime_error("Failed to open log file: " + actual_filename);
    }

    logging_enabled_ = true;
}

void Logger::unset_log_file() {
    check_context();
    
    // Close the log file if open
    if (log_file_.is_open()) {
        log_file_.close();
    }
    
    logging_enabled_ = false;
    per_rank_logging_ = false;
    base_filename_.clear();
}

void Logger::open_per_rank_log() {
    check_context();

    // If already logging per-rank or no base filename, return
    if (per_rank_logging_ || base_filename_.empty()) {
        return;
    }

    // Close the main log file if open
    if (log_file_.is_open()) {
        log_file_.close();
    }

    // Create per-rank filename
    std::ostringstream rank_str;
    rank_str << std::setfill('0') << std::setw(5) << MPI::MPI::rank;
    std::string per_rank_filename = base_filename_ + ".rank" + rank_str.str() + ".txt";

    // Open per-rank log file
    log_file_.open(per_rank_filename, std::ios::out | std::ios::trunc);

    if (!log_file_.is_open()) {
        throw std::runtime_error("Failed to open per-rank log file: " + per_rank_filename);
    }

    per_rank_logging_ = true;
}

void Logger::set_log_level(LogLevel level) {
    min_log_level_ = level;
}

std::string Logger::get_level_name(LogLevel level) {
    switch (level) {
        case LogLevel::TRACE:    return "TRACE";
        case LogLevel::DEBUG:    return "DEBUG";
        case LogLevel::INFO:     return "INFO";
        case LogLevel::WARNING:  return "WARNING";
        case LogLevel::ERROR:    return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default:                 return "UNKNOWN";
    }
}

const char* Logger::get_level_color(LogLevel level) {
    switch (level) {
        case LogLevel::TRACE:    return COLOR_TRACE;
        case LogLevel::DEBUG:    return COLOR_DEBUG;
        case LogLevel::INFO:     return COLOR_INFO;
        case LogLevel::WARNING:  return COLOR_WARNING;
        case LogLevel::ERROR:    return COLOR_ERROR;
        case LogLevel::CRITICAL: return COLOR_CRITICAL;
        default:                 return COLOR_RESET;
    }
}

std::string Logger::format_message(LogLevel level, const std::string& message, bool use_color) {
    std::ostringstream result;
    
    // Build prefix: [SF++][LEVEL][>RANK<]:
    std::string prefix;
    std::ostringstream prefix_oss;
    
    if (use_color) {
        prefix_oss << get_level_color(level);
    }
    
    // Get level name and pad to 8 characters (longest is "CRITICAL")
    std::string level_name = get_level_name(level);
    int padding = 8 - level_name.length();
    int left_pad = padding / 2;
    int right_pad = padding - left_pad;
    
    prefix_oss << "[SF++]["
               << std::string(left_pad, ' ') << level_name << std::string(right_pad, ' ')
               << "][>"
               << std::setfill('0') << std::setw(5) << MPI::MPI::rank << "<]: ";
    
    if (use_color) {
        prefix_oss << COLOR_RESET;
    }
    
    prefix = prefix_oss.str();
    
    // Split message into lines and prefix each one
    std::istringstream msg_stream(message);
    std::string line;
    bool first_line = true;
    
    while (std::getline(msg_stream, line)) {
        if (!first_line) {
            result << "\n";
        }
        result << prefix << line;
        first_line = false;
    }
    
    return result.str();
}

void Logger::log_internal(LogLevel level, const std::string& message, bool root_only) {
    check_context();
    
    // Check if we should log based on minimum level
    if (level < min_log_level_) {
        return;
    }
    
    if (root_only && MPI::MPI::rank != 0) {
        return;
    }
    
    // Format message for file (no color)
    std::string file_output = format_message(level, message, false);
    
    // Format message for stdout (with color)
    std::string stdout_output = format_message(level, message, true);
    
    // Write to file if open, otherwise write to stdout/stderr
    if (log_file_.is_open()) {
        log_file_ << file_output << std::endl;
        if (auto_flush_) {
            log_file_.flush();
        }
    } else {
        // Only write to stdout/stderr if no log file is open
        if (level >= LogLevel::ERROR) {
            std::cerr << stdout_output << std::endl;
        } else {
            std::cout << stdout_output << std::endl;
        }
    }
    
    // In release mode, if this is an error or critical and we're not doing per-rank logging,
    // create per-rank log files
#ifdef NDEBUG
    if (level >= LogLevel::ERROR && !per_rank_logging_ && !base_filename_.empty()) {
        open_per_rank_log();
    }
#endif
}

void Logger::trace(const std::string& message, bool root_only) {
    log_internal(LogLevel::TRACE, message, root_only);
}

void Logger::debug(const std::string& message, bool root_only) {
    log_internal(LogLevel::DEBUG, message, root_only);
}

void Logger::info(const std::string& message, bool root_only) {
    log_internal(LogLevel::INFO, message, root_only);
}

void Logger::warning(const std::string& message, bool root_only) {
    log_internal(LogLevel::WARNING, message, root_only);
}

void Logger::error(const std::string& message, bool root_only) {
    log_internal(LogLevel::ERROR, message, root_only);
}

void Logger::critical(const std::string& message, bool root_only) {
    log_internal(LogLevel::CRITICAL, message, root_only);


}

} // namespace specfem
