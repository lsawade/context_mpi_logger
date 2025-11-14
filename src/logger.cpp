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

// ANSI color codes - bright versions for visibility on both light and dark backgrounds
const char* Logger::COLOR_RESET = "\033[0m";
const char* Logger::COLOR_TRACE = "\033[90m";      // Bright Black (Gray)
const char* Logger::COLOR_DEBUG = "\033[96m";      // Bright Cyan
const char* Logger::COLOR_INFO = "\033[0m";        // Default terminal color
const char* Logger::COLOR_WARNING = "\033[93m";    // Bright Yellow
const char* Logger::COLOR_ERROR = "\033[91m";      // Bright Red
const char* Logger::COLOR_CRITICAL = "\033[95m";   // Bright Magenta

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

    if (filename.empty()) {
        if (log_file_.is_open()) {
            log_file_.close();
        }
        logging_enabled_ = false;
        return;
    }

    if (log_file_.is_open()) {
        log_file_.close();
    }

    base_filename_ = filename;
    
#ifndef NDEBUG
    auto_flush_ = true;
    if (!per_rank) {
        per_rank = true;
    }
#else
    auto_flush_ = auto_flush_override;
#ifdef SPECFEM_ENABLE_PER_RANK_STDOUT
    if (!per_rank) {
        per_rank = true;
    }
#endif
#endif

    per_rank_logging_ = per_rank;

    std::string actual_filename = filename;

    if (per_rank) {
        std::ostringstream rank_str;
        rank_str << std::setfill('0') << std::setw(5) << MPI::MPI::rank;
        actual_filename += ".rank" + rank_str.str();
    } else {
        if (MPI::MPI::rank != 0) {
            logging_enabled_ = false;
            return;
        }
    }

    actual_filename += ".txt";

    log_file_.open(actual_filename, std::ios::out | std::ios::trunc);

    if (!log_file_.is_open()) {
        throw std::runtime_error("Failed to open log file: " + actual_filename);
    }

    logging_enabled_ = true;
}

void Logger::unset_log_file() {
    check_context();
    
    if (log_file_.is_open()) {
        log_file_.close();
    }
    
    logging_enabled_ = false;
    per_rank_logging_ = false;
    base_filename_.clear();
}

void Logger::open_per_rank_log() {
    check_context();

    if (per_rank_logging_ || base_filename_.empty()) {
        return;
    }

    if (log_file_.is_open()) {
        log_file_.close();
    }

    std::ostringstream rank_str;
    rank_str << std::setfill('0') << std::setw(5) << MPI::MPI::rank;
    std::string per_rank_filename = base_filename_ + ".rank" + rank_str.str() + ".txt";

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
    
    std::string prefix;
    std::ostringstream prefix_oss;
    
    std::string level_name = get_level_name(level);
    int padding = 8 - level_name.length();
    int left_pad = padding / 2;
    int right_pad = padding - left_pad;
    
    prefix_oss << "[SF++]["
               << std::string(left_pad, ' ') << level_name << std::string(right_pad, ' ')
               << "]";
    
#if defined(NDEBUG) && !defined(SPECFEM_ENABLE_PER_RANK_STDOUT)
    prefix_oss << ": ";
#else
    prefix_oss << "[>"
               << std::setfill('0') << std::setw(5) << MPI::MPI::rank << "<]: ";
#endif
    
    prefix = prefix_oss.str();
    
    std::istringstream msg_stream(message);
    std::string line;
    bool first_line = true;
    
    while (std::getline(msg_stream, line)) {
        if (!first_line) {
            result << "\n";
        }
        
        if (use_color) {
            result << get_level_color(level);
        }
        
        result << prefix << line;
        
        if (use_color) {
            result << COLOR_RESET;
        }
        
        first_line = false;
    }
    
    return result.str();
}

void Logger::log_internal(LogLevel level, const std::string& message, bool root_only) {
    check_context();
    
    if (level < min_log_level_) {
        return;
    }
    
    std::string file_output = format_message(level, message, false);
    std::string stdout_output = format_message(level, message, true);
    
    if (logging_enabled_) {
        if (log_file_.is_open()) {
            log_file_ << file_output << std::endl;
            if (auto_flush_) {
                log_file_.flush();
            }
        }
    } else {
#ifdef SPECFEM_ENABLE_PER_RANK_STDOUT
        if (root_only && MPI::MPI::rank != 0) {
            return;
        }
#else
        if (MPI::MPI::rank != 0) {
            return;
        }
#endif
        
        if (level >= LogLevel::ERROR) {
            std::cerr << stdout_output << std::endl;
        } else {
            std::cout << stdout_output << std::endl;
        }
    }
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
