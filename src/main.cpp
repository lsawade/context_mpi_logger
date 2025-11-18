#include "context.hpp"
#include "logger.hpp"
#include "logger_options.hpp"
#include "mpi_wrapper.hpp"
#include <iostream>

int main(int argc, char *argv[]) {
    {
        specfem::Context context(argc, argv);

        // Parse command-line options for logger configuration
        auto options = specfem::LoggerOptions::parse(argc, argv);

        // Handle help request
        if (options.help_requested()) {
            if (specfem::MPI::MPI::rank == 0) {
                std::cout << options.get_help_message() << std::endl;
            }
            return 0;
        }

        // Apply command-line options - these take priority over everything
        specfem::Logger::apply_options(options);

        // First test: output to terminal with colors
        // Note: set_log_level will be ignored if --log-level was provided
        specfem::Logger::set_log_level(specfem::LogLevel::TRACE);
        specfem::Logger::info("ALLRANKS YEAAH", false);
        specfem::Logger::info("=== Testing terminal output (with colors) ===");
        specfem::Logger::trace("This is a trace message");
        specfem::Logger::debug("This is a debug message");
        specfem::Logger::info("This is an info message");
        specfem::Logger::warning("This is a warning message");
        specfem::Logger::error("This is an error message");

        // Now switch to file output (if not already set via CLI)
        // Note: set_log_file will use CLI values if --log-file, --log-per-rank,
        // or --log-auto-flush were provided
        if (!options.log_file.has_value()) {
            specfem::Logger::info("\n=== Switching to file output ===");
            specfem::Logger::set_log_file("output");
        } else {
            specfem::Logger::info("\n=== Using CLI-specified log file ===");
        }
        
        specfem::Logger::info("This goes to file (no colors)");
        specfem::Logger::warning("Warning in file");
        specfem::Logger::error("Error in file");
        
        // Test multi-line message in file
        specfem::Logger::info("Multi-line message:\nLine 1\n  Line 2\n - Line 3");
        
        // Test from all ranks
        specfem::Logger::info("Message from all ranks", false);

        // Test error logging - this will create per-rank files in release mode
        if (specfem::MPI::MPI::rank == 2) {
            specfem::Logger::error("Test error from rank 2");
        }

        // Test trying to set log file again (should emit warning)
        specfem::Logger::set_log_file("another_output", true);

        // File output continues until Context destructor
        specfem::Logger::info("Final message to file");

        if (specfem::MPI::MPI::rank == 0) {
            std::cout << "\nDirect MPI access:" << std::endl;
            std::cout << "Total processes: " << specfem::MPI::MPI::size << std::endl;
            std::cout << "Current rank: " << specfem::MPI::MPI::rank << std::endl;
        }

        specfem::MPI::MPI::sync();
    }
   
    // Context goes out of scope here, MPI and Logger are finalized
    // specfem::Logger::info("This should not appear, as Logger is finalized"); // -> exits with code 1

    // Context destructor has cleaned up MPI, so we cannot use MPI here
    // specfem::MPI::MPI::sync(); // -> exits with code 1
    
    return 0;
}
