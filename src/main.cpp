#include "context.hpp"
#include "logger.hpp"
#include "mpi_wrapper.hpp"
#include <iostream>

int main(int argc, char *argv[]) {
    {
        specfem::Context context(argc, argv);

        // Set log file - in release mode, creates single file
        // In debug mode or when errors occur, creates per-rank files
        specfem::Logger::set_log_file("output");

        // Debug mode: all ranks print by default
        // Release mode: only root prints by default
        specfem::Logger::log("Normal log message");
        specfem::Logger::log("Message from all ranks", false);
        specfem::Logger::log(42);
        specfem::Logger::log(3.14159);

        // Test error logging - this will create per-rank files in release mode
        if (specfem::MPI::MPI::rank == 2) {
            specfem::Logger::error("Test error from rank 2");
        }

        if (specfem::MPI::MPI::rank == 0) {
            std::cout << "\nDirect MPI access:" << std::endl;
            std::cout << "Total processes: " << specfem::MPI::MPI::size << std::endl;
            std::cout << "Current rank: " << specfem::MPI::MPI::rank << std::endl;
        }

        specfem::MPI::MPI::sync();
    }

    try {
        specfem::Logger::log("This will fail - Context out of scope");
    } catch (const std::runtime_error &e) {
        std::cout << "\n✓ Caught expected error: " << e.what() << std::endl;
    }
    
    try {
        specfem::MPI::MPI::sync();
    } catch (const std::runtime_error &e) {
        std::cout << "✓ Caught expected error on MPI sync: " << e.what() << std::endl;
    }
    return 0;
}
