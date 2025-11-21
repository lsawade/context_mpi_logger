#include "context.hpp"
#include "logger.hpp"
#include "logger_options.hpp"
#include "mpi_wrapper.hpp"
#include <iostream>

// Example custom class with stream operator
class MyCustomObject {
public:
    MyCustomObject(int id, const std::string& name) : id_(id), name_(name) {}
    
    friend std::ostream& operator<<(std::ostream& os, const MyCustomObject& obj) {
        os << "MyCustomObject{id=" << obj.id_ << ", name=\"" << obj.name_ << "\"}";
        return os;
    }
    
private:
    int id_;
    std::string name_;
};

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
        
        // Test stream-based logging
        specfem::Logger::info_stream() << "=== Testing stream-based logging ===" << std::endl;
        specfem::Logger::info_stream() << "Simple stream message" << std::endl;
        
        int value = 42;
        double pi = 3.14159;
        std::string name = "test";
        
        specfem::Logger::info_stream() << "Integer: " << value << ", Double: " << pi << ", String: " << name << std::endl;
        specfem::Logger::warning_stream() << "Warning with value: " << value << std::endl;
        specfem::Logger::error_stream() << "Error with pi: " << pi << std::endl;
        
        // Test all ranks streaming
        specfem::Logger::info_stream(false) << "Stream from rank " << specfem::MPI::MPI::rank << std::endl;
        
        // Test different log levels with streams
        specfem::Logger::trace_stream() << "Trace stream message" << std::endl;
        specfem::Logger::debug_stream() << "Debug stream message" << std::endl;
        specfem::Logger::critical_stream() << "Critical stream message!" << std::endl;
        
        // Test with custom objects
        MyCustomObject obj(123, "TestObject");
        specfem::Logger::info_stream() << "Custom object: " << obj << std::endl;
        
        // Test multiple objects in one stream
        MyCustomObject obj1(1, "First");
        MyCustomObject obj2(2, "Second");
        specfem::Logger::info_stream() << "Two objects: " << obj1 << " and " << obj2 << std::endl;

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
        
        // Test stream-based logging to file
        specfem::Logger::info_stream() << "Stream-based message to file: " << value << std::endl;
        specfem::Logger::warning_stream() << "Stream warning to file: " << pi << std::endl;
        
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
