# Logger and MPI 

## Quick Start

```bash
rm -rf release && cmake -S . -B release -DCMAKE_BUILD_TYPE=Release && cmake --build release -j && cd release && mpirun -n 4 ./main && cd ..
```

same but debug mode

```bash
rm -rf debug && cmake -S . -B debug -DCMAKE_BUILD_TYPE=Debug && cmake --build debug -j && cd debug && mpirun -n 4 ./main && cd ..
```

Forcing output from all ranks to stdout (for debugging)

```bash
rm -rf release &&  cmake -S . -B release -DCMAKE_BUILD_TYPE=Release -DSPECFEM_ENABLE_PER_RANK_STDOUT=ON && cmake --build release -j && cd release && mpirun -n 4 ./main  && cd ..
```

```bash
rm -rf debug && cmake -S . -B debug -DCMAKE_BUILD_TYPE=Debug -DSPECFEM_ENABLE_PER_RANK_STDOUT=ON && cmake --build debug -j && cd debug && mpirun -n 4 ./main  && cd ..
```

## Behavior Reference Tables

### Table 1: Output Destination Behavior

| Build Type | Log File Set? | `SPECFEM_ENABLE_PER_RANK_STDOUT` | `root_only` param | Output Destination |
|------------|---------------|----------------------------------|-------------------|--------------------|
| **Debug** | No | OFF (default) | `true` (default) | stdout (rank 0 only, with colors) |
| **Debug** | No | OFF (default) | `false` | stdout (rank 0 only, with colors) |
| **Debug** | No | ON | `true` (default) | stdout (rank 0 only, with colors) |
| **Debug** | No | ON | `false` | stdout (all ranks, with colors) |
| **Debug** | Yes | OFF (default) | `true` (default) | Per-rank files (all ranks, no colors) |
| **Debug** | Yes | OFF (default) | `false` | Per-rank files (all ranks, no colors) |
| **Debug** | Yes | ON | `true` (default) | Per-rank files (all ranks, no colors) |
| **Debug** | Yes | ON | `false` | Per-rank files (all ranks, no colors) |
| **Release** | No | OFF (default) | `true` (default) | stdout (rank 0 only, with colors) |
| **Release** | No | OFF (default) | `false` | stdout (rank 0 only, with colors) |
| **Release** | No | ON | `true` (default) | stdout (rank 0 only, with colors) |
| **Release** | No | ON | `false` | stdout (all ranks, with colors) |
| **Release** | Yes | OFF (default) | `true` (default) | Single file (rank 0 only, no colors) |
| **Release** | Yes | OFF (default) | `false` | Single file (rank 0 only, no colors) |
| **Release** | Yes | ON | `true` (default) | Per-rank files (all ranks, no colors) |
| **Release** | Yes | ON | `false` | Per-rank files (all ranks, no colors) |

**Notes:**
- **For stdout output**: 
  - By default (`SPECFEM_ENABLE_PER_RANK_STDOUT=OFF`): The `root_only` parameter is **ignored** - only rank 0 prints to stdout to prevent mangled output
  - With `SPECFEM_ENABLE_PER_RANK_STDOUT=ON`: The `root_only` parameter is **respected** - you can control per-message whether only rank 0 or all ranks print
- **For file output**: 
  - In **Debug mode**: All ranks always write to their own per-rank files, regardless of `root_only` parameter
  - In **Release mode with `SPECFEM_ENABLE_PER_RANK_STDOUT=OFF`**: Only rank 0 writes to single file, `root_only` is ignored
  - In **Release mode with `SPECFEM_ENABLE_PER_RANK_STDOUT=ON`**: All ranks write to per-rank files, regardless of `root_only` parameter
- `SPECFEM_ENABLE_PER_RANK_STDOUT=ON` enables the **option** for all ranks to print to stdout (when `root_only=false`), useful for debugging but output may be interleaved

### Table 2: File Creation Behavior

| Build Type | Log File Set? | `SPECFEM_ENABLE_PER_RANK_STDOUT` | File(s) Created |
|------------|---------------|----------------------------------|-----------------|
| **Debug** | Yes | OFF or ON | Per-rank files for all ranks (`output.rank00000.txt`, `output.rank00001.txt`, etc.) |
| **Debug** | No | OFF or ON | No files created |
| **Release** | Yes | OFF (default) | Single file (`output.txt`) - rank 0 only |
| **Release** | Yes | ON | Per-rank files for all ranks (`output.rank00000.txt`, `output.rank00001.txt`, etc.) |
| **Release** | No | OFF or ON | No files created |

### Table 3: Log Level Filtering

| Log Level Set | TRACE visible? | DEBUG visible? | INFO visible? | WARNING visible? | ERROR visible? | CRITICAL visible? |
|---------------|----------------|----------------|---------------|------------------|----------------|-------------------|
| TRACE | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| DEBUG | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ |
| INFO (default) | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ |
| WARNING | ❌ | ❌ | ❌ | ✅ | ✅ | ✅ |
| ERROR | ❌ | ❌ | ❌ | ❌ | ✅ | ✅ |
| CRITICAL | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ |

**Default:** `LogLevel::INFO` (can be changed with `Logger::set_log_level()`)

### Table 4: Auto-Flush Behavior

| Build Type | Auto-Flush Enabled? |
|------------|---------------------|
| **Debug** | Yes (always) |
| **Release** | No (unless explicitly set with `set_log_file(..., false, true)`) |

### Summary of Key Parameters

1. **CMake Options:**
   - `CMAKE_BUILD_TYPE`: `Debug` or `Release` - controls file strategy and auto-flush
   - `SPECFEM_ENABLE_PER_RANK_STDOUT`: `ON` or `OFF` - allows all ranks to print to stdout

2. **Runtime Functions:**
   - `Logger::set_log_file(filename)` - Enable file logging
   - `Logger::unset_log_file()` - Disable file logging, return to stdout
   - `Logger::set_log_level(LogLevel)` - Set minimum log level filter

3. **Logging Function Parameters:**
   - `root_only` (default: `true`) - If `true`, only rank 0 logs to stdout. If `false`, all ranks log.
   - Note: When logging to files in Debug mode, `root_only` is ignored (all ranks write to per-rank files)

4. **Log Levels (in order):**
   - `TRACE` → `DEBUG` → `INFO` → `WARNING` → `ERROR` → `CRITICAL`




