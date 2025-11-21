# MPI-Aware Logger

A simple, flexible logging system for MPI applications with colored terminal output and file logging.

## Quick Start

**Release mode** (only rank 0 prints):
```bash
rm -rf release && cmake -S . -B release -DCMAKE_BUILD_TYPE=Release && cmake --build release -j && cd release && mpirun -n 4 ./main && cd ..
```

**Debug mode** (all ranks print):
```bash
rm -rf debug && cmake -S . -B debug -DCMAKE_BUILD_TYPE=Debug && cmake --build debug -j && cd debug && mpirun -n 4 ./main && cd ..
```

**Override defaults** with `--log-per-rank`:
```bash
# Release mode with all ranks (for debugging)
mpirun -n 4 ./main --log-per-rank=true

# Debug mode with only rank 0 (cleaner output)
mpirun -n 4 ./main --log-per-rank=false
```

## Key Features

- **6 log levels**: TRACE, DEBUG, INFO (default), WARNING, ERROR, CRITICAL
- **Colored terminal output**: Automatically disabled for file logging
- **Per-rank or single-file logging**: Controlled by build type and runtime options
- **Build-type defaults**:
  - **Debug**: All ranks print, per-rank files, auto-flush ON
  - **Release**: Only rank 0 prints, single file, auto-flush OFF

## Command-Line Options

```bash
--log-file=<filename>              # Set log file (overrides code)
--log-per-rank=<true|false>        # Enable per-rank output (overrides build type)
--log-auto-flush=<true|false>      # Enable auto-flush (Release only)
--log-level=<LEVEL>                # Set minimum level
```

## Usage Example

```cpp
#include "context.hpp"
#include "logger.hpp"
#include "logger_options.hpp"

int main(int argc, char* argv[]) {
    specfem::Context context(argc, argv);
    auto options = specfem::LoggerOptions::parse(argc, argv);

    // Apply CLI options FIRST (highest priority)
    specfem::Logger::apply_options(options);

    // Set defaults only if CLI didn't provide them
    if (!options.log_file.has_value()) {
        specfem::Logger::set_log_file("output");
    }

    // Traditional string-based logging
    specfem::Logger::info("Hello from MPI!");
    specfem::Logger::warning("This is a warning", false); // false = all ranks
    specfem::Logger::error("Critical error!");
    
    // Stream-based logging (new!)
    int value = 42;
    double pi = 3.14159;
    specfem::Logger::info_stream() << "Value: " << value << ", Pi: " << pi << std::endl;
    specfem::Logger::warning_stream() << "Warning with data: " << value << std::endl;
    
    // Works with any object that has operator<<
    MyCustomObject obj(123, "name");
    specfem::Logger::info_stream() << "Custom object: " << obj << std::endl;

    return 0;
}
```

## Stream-Based Logging

The logger now supports C++ stream-style syntax for convenient message construction:

```cpp
// Basic usage
Logger::info_stream() << "Processing item " << i << " of " << total << std::endl;

// Multiple types
Logger::warning_stream() << "Value: " << 42 << ", Pi: " << 3.14 << std::endl;

// Custom objects (requires operator<< overload)
MyObject obj;
Logger::info_stream() << "Object: " << obj << std::endl;

// All log levels supported
Logger::trace_stream() << "Trace message" << std::endl;
Logger::debug_stream() << "Debug message" << std::endl;
Logger::info_stream() << "Info message" << std::endl;
Logger::warning_stream() << "Warning message" << std::endl;
Logger::error_stream() << "Error message" << std::endl;
Logger::critical_stream() << "Critical message" << std::endl;

// Control which ranks log (parameter to stream method)
Logger::info_stream(false) << "From rank " << MPI::MPI::rank << std::endl;  // All ranks
Logger::info_stream(true) << "Only from rank 0" << std::endl;                // Root only
Logger::info_stream() << "Default behavior" << std::endl;                    // Uses ROOT_ONLY default
```

**How it works**:
- Returns a `LogStream` object that accumulates content
- Flushes to the logger when `std::endl` or `std::flush` is used
- Automatically flushes when the stream object is destroyed
- Works with any type that has `operator<<(std::ostream&, const T&)`

**Comparison**:

```cpp
// Traditional style
Logger::info("Value: " + std::to_string(value) + ", Pi: " + std::to_string(pi));

// Stream style (cleaner!)
Logger::info_stream() << "Value: " << value << ", Pi: " << pi << std::endl;
```

## Output Format

- **Release (default)**: `[SF++][LEVEL]: message`
- **Debug or --log-per-rank=true**: `[SF++][LEVEL][>RANK<]: message`

## Configuration Priority

1. **Command-line options** (highest)
2. **Programmatic calls** (`set_log_file()`, `set_log_level()`)
3. **Build type defaults** (Debug vs Release)

**Important**:
- `set_log_file()` can only be called once - subsequent calls emit a warning and are ignored
- CLI options always override programmatic settings
- Check `options.has_value()` before calling `set_*()` to avoid redundant calls

## Behavior Summary

| Build Type | Default Stdout | Default Files | Override With |
|------------|---------------|---------------|---------------|
| **Debug** | All ranks + rank numbers | Per-rank files | `--log-per-rank=false` |
| **Release** | Rank 0 only, no numbers | Single file | `--log-per-rank=true` |

**File naming**:
- Single file: `output.txt`
- Per-rank files: `output.rank00000.txt`, `output.rank00001.txt`, etc.
