#include "context.hpp"
#include "logger.hpp"
#include "mpi_wrapper.hpp"
#include <iostream>

int main(int argc, char *argv[]) {
    {
        specfem::Context context(argc, argv);

        // First test: output to terminal with colors
        specfem::Logger::set_log_level(specfem::LogLevel::TRACE);
        specfem::Logger::info("=== Testing terminal output (with colors) ===");
        specfem::Logger::trace("This is a trace message");
        specfem::Logger::debug("This is a debug message");
        specfem::Logger::info("This is an info message");
        specfem::Logger::warning("This is a warning message");
        
        // Now switch to file output
        specfem::Logger::info("\n=== Switching to file output ===");
        specfem::Logger::set_log_file("output");
        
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
        
        // Now unset the file and go back to terminal
        specfem::Logger::unset_log_file();
        specfem::Logger::info("\n=== Back to terminal output (with colors) ===");
        specfem::Logger::trace("Trace to terminal");
        specfem::Logger::warning("Warning to terminal");
        specfem::Logger::critical("Critical to terminal");

        if (specfem::MPI::MPI::rank == 0) {
            std::cout << "\nDirect MPI access:" << std::endl;
            std::cout << "Total processes: " << specfem::MPI::MPI::size << std::endl;
            std::cout << "Current rank: " << specfem::MPI::MPI::rank << std::endl;
        }

        specfem::MPI::MPI::sync();
    }

    try {
        specfem::MPI::MPI::sync();
    } catch (const std::runtime_error &e) {
        std::cout << "✓ Caught expected error on MPI sync: " << e.what() << std::endl;
    }

    try {
        specfem::Logger::log("This will fail - Context out of scope");
    } catch (const std::runtime_error &e) {
        std::cout << "\n✓ Caught expected error: " << e.what() << std::endl;
    }
    
    
    return 0;
}
