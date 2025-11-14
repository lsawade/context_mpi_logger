#pragma once

#include "mpi_wrapper.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <string>

#ifndef NDEBUG
#define ALLRANKS false  // Debug mode: all ranks print by default
#else
#define ALLRANKS true   // Release mode: only root prints by default
#endif
    

namespace specfem {

class Context;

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
     * @brief Log an error message and create per-rank log file if not already created
     * 
     * @param message Error message to log
     */
    static void error(const std::string& message);

    template <typename T>
    static void log(const T& message, bool root_only = ALLRANKS) {
        check_context();

        if (root_only && MPI::MPI::rank != 0) return;

        std::ostringstream oss;
        oss << "[Rank " << MPI::MPI::rank << "] " << message;
        const std::string output = oss.str();

        // Also write to log file if enabled
        if (log_file_.is_open()) {
            log_file_ << output << std::endl;
            if (auto_flush_) {
                log_file_.flush();
            }
        } else {
            // If no log file, print to stdout
            std::cout << output << std::endl;
        }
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

    static void initialize(Context* context);
    static void finalize();
    static void open_per_rank_log();

    static void check_context() {
        if (context_ptr_ == nullptr) {
            std::cerr << "ERROR: Logger used outside Context scope" << std::endl;
            std::exit(1);
        }
    }

    friend class Context;
};

} // namespace specfem
