#include "logger.hpp"
#include "context.hpp"

namespace specfem {

Context* Logger::context_ptr_ = nullptr;
std::ofstream Logger::log_file_;
std::string Logger::base_filename_;
bool Logger::logging_enabled_ = false;
bool Logger::per_rank_logging_ = false;
bool Logger::auto_flush_ = false;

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

void Logger::error(const std::string& message) {
    check_context();

    // In release mode, if we're not already doing per-rank logging,
    // create per-rank log files for error output
#ifdef NDEBUG
    if (!per_rank_logging_ && !base_filename_.empty()) {
        open_per_rank_log();
    }
#endif

    std::ostringstream oss;
    oss << "[Rank " << MPI::MPI::rank << "] ERROR: " << message;
    const std::string output = oss.str();

    // Always print errors to stderr
    std::cerr << output << std::endl;

    // Also write to log file if enabled
    if (log_file_.is_open()) {
        log_file_ << output << std::endl;
        log_file_.flush(); // Always flush errors
    }


}

} // namespace specfem
