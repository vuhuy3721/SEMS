# SEMS Development Guidelines for Agentic Coding Agents

## Overview

SEMS (SIP Express Media Server) is a C++ media server for SIP-based VoIP services with optional Python modules. This document provides essential guidelines for agentic coding agents working in this repository.

## Build Commands

### Basic Build Workflow
```bash
# Create build directory (out-of-source builds required)
mkdir -p build && cd build

# Configure with default options
cmake ..

# Build everything
make

# Install (default prefix: /usr/local)
sudo make install
```

### Feature-Specific Builds
Enable optional features with CMake flags:
```bash
# Enable all common features
cmake .. \
  -DSEMS_USE_OPUS=ON \
  -DSEMS_USE_SPANDSP=ON \
  -DSEMS_USE_MP3=ON \
  -DSEMS_USE_PYTHON=ON \
  -DSEMS_USE_TTS=ON

# Minimal build (disable Python and monitoring)
cmake .. -DSEMS_USE_PYTHON=OFF -DSEMS_USE_MONITORING=OFF

# Debug build with AddressSanitizer
cmake .. -DCMAKE_BUILD_TYPE=Debug -DSEMS_USE_ASAN=ON
```

### Excluding Modules
Exclude specific modules to reduce build size:
```bash
# Exclude specific applications
cmake .. -DEXCLUDE_APP_MODULES="voicemail webconference click2dial"

# Exclude DSM modules  
cmake .. -DEXCLUDE_DSM_MODULES="mod_conference mod_py"

# Exclude core codec plugins
cmake .. -DEXCLUDE_CORE_MODULES="echo adpcm"
```

### Package Creation
```bash
# Generate source tarball
make package_source

# Generate RPM source tarball (for rpmbuild)
make rpmtar

# Generate documentation
make doc          # Basic docs
make fulldoc      # Full docs with source cross-references
```

## Testing Commands

### Running Tests
```bash
# Run all tests
make test
# or
ctest

# Run tests with verbose output
ctest -V

# Run specific test (if individual tests were defined)
# Note: SEMS currently has one main test executable 'sems_tests'
./core/sems_tests

# Run tests with output on failure
ctest --output-on-failure
```

### Test Structure
- Tests are located in `core/tests/`
- Uses custom FCT testing framework (not Google Test or Catch2)
- Single test executable: `sems_tests`
- Test suites include: SDP parsing, SIP headers, URI parsing, JSON args, authentication, Replaces header handling
- No support for running individual test functions - all tests run together

### Adding New Tests
- Add test files to `core/tests/` following existing patterns
- Include both `.h` and `.cpp` files
- Register new test suite in `sems_tests.cpp` with `FCTMF_SUITE_CALL()`
- Follow existing test structure using FCT macros

## Code Style Guidelines

### C++ Code Style

#### Formatting
- **Formatter**: Use `clang-format` with provided `.clang-format` config
- **Indentation**: 2 spaces (no tabs)
- **Column limit**: 110 characters
- **Pointer alignment**: Right (`Type* var`, not `Type *var`)
- **Braces**: Always insert braces, custom break style
- **Includes**: Do not sort includes automatically

Run formatter:
```bash
# Format C++ files
find ./apps/conference -type f \( -name "*.cpp" -o -name "*.h" -o -name "*.c" \) -exec clang-format -i {} +
find ./core/tests -type f \( -name "*.cpp" -o -name "*.h" -o -name "*.c" \) -exec clang-format -i {} +
```

#### Naming Conventions
- **Classes**: UpperCamelCase (`AmSipDialog`, `Conference`)
- **Functions**: lowerCamelCase (`initLogging()`, `parseSdp()`)
- **Variables**: lowerCamelCase (`pendingInvites`, `sdpLocal`)
- **Constants**: UPPER_SNAKE_CASE (`DEFAULT_AUDIO_TABLE`, `APP_NAME`)
- **Member variables**: lowerCamelCase (no special prefix/suffix)
- **Private members**: Often prefixed with underscore in some files, but not consistently enforced

#### Header Structure
- **Header guards**: Use `#ifndef FileName_h` pattern
- **Includes**: Group system includes, then local includes
- **Documentation**: Use Doxygen-style comments with `/** */`
- **Copyright**: Include standard SEMS GPL header with copyright notice

#### Error Handling
- **Logging**: Use `ERROR()`, `WARN()`, `INFO()`, `DBG()` macros from `log.h`
- **Exceptions**: Limited use; prefer error codes and logging
- **Memory management**: Primarily manual with `new`/`delete`; use smart pointers sparingly
- **Null checks**: Always check pointers before dereferencing

#### C++ Standards and Features
- **Standard**: C++11 minimum (`set(CMAKE_CXX_STANDARD 11)`)
- **Compiler flags**: `-Wall -O2 -D_THREAD_SAFE -D_REENTRANT`
- **Avoid**: Modern C++14/17/20 features unless proven compatible with target systems
- **Templates**: Used moderately; avoid complex template metaprogramming

### Python Code Style

#### Formatting
- **Formatter**: Use `black` for Python files
- **Run formatter**:
  ```bash
  find . -type f -name "*.py" -exec python3 -m black {} +
  ```

#### Structure
- **Imports**: Standard Python import organization
- **Simple scripts**: Many Python files are simple utility scripts (3-50 lines)
- **Modules**: Located in app directories (`apps/ivr/`, `apps/py_sems/`, etc.)
- **Integration**: Python code integrates with C++ core via embedded interpreter

#### Conventions
- **Naming**: Follow PEP 8 (snake_case for functions/variables)
- **Documentation**: Minimal inline comments; rely on context
- **Error handling**: Use standard Python exceptions
- **Dependencies**: Assume Python 3.x availability

## Project Structure

### Directory Layout
```
.
├── apps/                 # Application modules (conference, voicemail, sbc, etc.)
├── core/                 # Core SEMS functionality
│   ├── ampi/             # AMPI interface definitions  
│   ├── amci/             # AMCI codec interface
│   ├── plug-in/          # Codec and plugin modules
│   └── tests/            # Core test suite
├── cmake/                # CMake configuration and Find modules
├── doc/                  # Documentation and tutorials
├── tools/                # Utility scripts and tools
└── pkg/                  # Packaging configurations
```

### Module Types
- **Application modules**: Full SIP applications (e.g., `conference`, `voicemail`)
- **Core plugins**: Codec implementations and low-level functionality
- **DSM modules**: State machine scripting extensions (`apps/dsm/mods/`)
- **Call control modules**: SBC call control logic (`apps/sbc/call_control/`)

## Dependencies and Libraries

### Required Dependencies
- **libevent2**: Core event loop (required)
- **CMake 3.17+**: Build system

### Optional Dependencies (Feature Flags)
- **Python 3**: For IVR and Python modules (`SEMS_USE_PYTHON`)
- **Opus**: Opus codec support (`SEMS_USE_OPUS`)
- **spandsp**: DTMF detection and G.722 (`SEMS_USE_SPANDSP`)
- **LAME/mpg123**: MP3 support (`SEMS_USE_MP3`)
- **Flite**: Text-to-speech (`SEMS_USE_TTS`)
- **OpenSSL**: TLS support (`SEMS_USE_OPENSSL`)
- **MySQL++**: Database connectivity (`auto-detected`)
- **libev**: JSON-RPC support (`auto-detected`)

### System Compatibility
- **Linux**: Primary development platform
- **FreeBSD**: Supported with specific configurations
- **macOS**: Build tested via CI
- **RHEL/CentOS**: 7-10 supported
- **Debian/Ubuntu**: 11-13 supported

## Development Best Practices

### When Adding New Features
1. **Check existing patterns**: Look at similar modules in `apps/` directory
2. **Use CMake properly**: Add to appropriate `CMakeLists.txt` files
3. **Handle dependencies**: Use `find_package()` and conditional compilation
4. **Add configuration**: Provide sample config files in `etc/` subdirectories
5. **Document**: Add README files following existing patterns

### When Fixing Bugs
1. **Reproduce first**: Understand the issue through logs and testing
2. **Minimal changes**: Prefer targeted fixes over refactoring
3. **Test coverage**: Add test cases to `core/tests/` when possible
4. **Backward compatibility**: Maintain config file and API compatibility

### Memory and Performance
- **Memory leaks**: Critical in long-running server processes
- **Thread safety**: Assume multi-threaded environment
- **Performance**: Optimize hot paths; avoid unnecessary allocations
- **Logging**: Use appropriate log levels; avoid excessive debug logging in production

## Special Considerations

### Licensing
- **Dual license**: GPL v2+ with OpenSSL exception, or proprietary
- **Contributions**: Must comply with licensing terms in `doc/COPYING`
- **Patent encumbered codecs**: Handle carefully (G.729, MP3 encoding)

### Embedded Systems
- **Resource constraints**: Code should work on embedded devices (OpenWRT)
- **Memory usage**: Minimize heap allocations where possible
- **CPU efficiency**: Optimize audio processing paths

### Security
- **Input validation**: Always validate SIP messages and user input
- **Buffer overflows**: Use safe string functions
- **Authentication**: Implement proper SIP authentication mechanisms
- **TLS**: Support secure transport when OpenSSL is available

## Available Tools and Scripts

### Build Helper Scripts
- `beautify.sh`: Format C++ and Python code
- Dockerfiles: For containerized builds (`Dockerfile-*`)
- Debian packaging: `pkg/deb/` directory with packaging configs

### Monitoring and Management
- **Monitoring app**: In-memory AVP database for call tracking
- **Python tools**: Various CLI utilities in `apps/*/tools/`
- **Rust tools**: Some monitoring tools in Rust (`apps/monitoring/tools/sems-list-finished-calls/`)

This guide should enable agentic coding agents to effectively contribute to the SEMS codebase while maintaining consistency with existing patterns and practices.