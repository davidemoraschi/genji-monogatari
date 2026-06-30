# Genji Monogatari - Development Setup Guide

## Quick Start (5 minutes)

### Prerequisites Check

```bash
# Check CMake
cmake --version          # Should be 3.10+

# Check Visual Studio
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

# Check Git
git --version           # Should be 2.30+
```

### Step 1: Install vcpkg (first time only)

```bash
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
```

### Step 2: Install Dependencies

```bash
C:\vcpkg\vcpkg install wxwidgets:x64-windows-static
```

This takes ~10-15 minutes on first run (builds from source).

### Step 3: Build Genji

```bash
cd path\to\genji-monogatari
build.cmd Release
```

Output: `build\Release\genji-monogatari.exe`

## Detailed Setup

### 1. Visual Studio Installation

- Download Visual Studio 2022 Community Edition
- Install with C++ workload (Desktop development with C++)
- Include CMake tools in the installation

**Verification:**
```bash
where cl.exe                    # Should find MSVC compiler
where cmake                     # Should find CMake
```

### 2. CMake Installation

- Download from https://cmake.org/download/
- Choose "Windows x64 Installer"
- Check "Add CMake to system PATH" during installation

**Verification:**
```bash
cmake --version
cmake-gui                       # GUI tool for configuration
```

### 3. vcpkg Setup

Create standalone vcpkg installation:

```bash
# Clone repository
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg

# Bootstrap (creates vcpkg.exe)
cd C:\vcpkg
.\bootstrap-vcpkg.bat

# Verify
.\vcpkg --version
```

### 4. Install wxWidgets

```bash
C:\vcpkg\vcpkg install wxwidgets:x64-windows-static

# List installed packages
C:\vcpkg\vcpkg list
```

**Expected output:**
```
wxwidgets:x64-windows-static   3.2.1             Windows x64
```

## Building

### Full Release Build

```bash
cd C:\sources\genji-monogatari
build.cmd Release
```

### Debug Build (with symbols)

```bash
build.cmd Debug
```

### Clean Rebuild

```bash
build.cmd Release --clean
```

## Troubleshooting

### Issue: "cl.exe not found"

**Solution:** Run Visual Studio's vcvars batch file:
```bash
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
```

### Issue: "wxWidgets not found"

**Solution:** Reinstall wxWidgets:
```bash
C:\vcpkg\vcpkg remove wxwidgets:x64-windows-static
C:\vcpkg\vcpkg install wxwidgets:x64-windows-static --force
```

### Issue: "CMake configuration failed"

**Solution:** Delete CMakeCache and rebuild:
```bash
cd genji-monogatari
rmdir /s /q build
build.cmd Release
```

### Issue: Port 8080 already in use

**Solution:** Find and kill process using port:
```bash
netstat -ano | findstr :8080
taskkill /PID <PID> /F
```

## Development Workflow

### Edit Source

1. Edit C++ files in `src/`
2. Changes to CMakeLists.txt will trigger reconfiguration

### Compile

```bash
# Fast incremental build
cmake --build build --config Release --parallel 4

# Or: full rebuild if CMakeLists.txt changed
build.cmd Release
```

### Debug

Using Visual Studio:

```bash
# Generate Visual Studio solution
cmake -S . -B build -G "Visual Studio 17 2022" \
    -DVCPKG_ROOT=C:\vcpkg

# Open in Visual Studio
start build\genji-monogatari.sln
```

Then:
1. Set startup project to `genji-monogatari`
2. Press F5 to debug
3. Breakpoints work as expected

### Adding New Files

1. Create file in `src/` (e.g., `src/features/NewFeature.cpp`)
2. Add to CMakeLists.txt:
   ```cmake
   add_executable(genji-monogatari WIN32
       src/main.cpp
       src/ui/MainFrame.cpp
       src/snowflake/SnowflakeConnection.cpp
       src/features/NewFeature.cpp      # <-- Add here
       res/app.rc
   )
   ```
3. Rebuild: `build.cmd Release`

## Performance Analysis

### Build Time

- Clean build: ~60-90 seconds (first time vcpkg)
- Incremental: ~10-20 seconds
- Link time: ~15-30 seconds

### Runtime Performance

Measure with Performance Monitor:

```bash
# Start monitoring before running application
perfmon /sys

# Launch application
build\Release\genji-monogatari.exe

# Monitor:
# - Memory: should stay ~40-50 MB
# - CPU: should drop to 0% idle
# - Disk I/O: minimal after startup
```

## Creating Release Build

### Compress with UPX

```bash
# Install UPX (optional)
choco install upx

# Compress executable
upx -9 build\Release\genji-monogatari.exe
```

Result: ~15 MB → ~6 MB (with similar runtime performance)

### Create Installer

Use NSIS or MSI:

```nsis
; install.nsi
!include "MUI2.nsh"

; ... configuration ...

Section "Install"
    SetOutPath "$INSTDIR"
    File "build\Release\genji-monogatari.exe"
    CreateShortCut "$SMPROGRAMS\Genji Monogatari.lnk" "$INSTDIR\genji-monogatari.exe"
SectionEnd
```

Compile with:
```bash
makensis install.nsi
```

## Testing

### Manual Testing Checklist

- [ ] Application starts in fullscreen
- [ ] Button visible and clickable
- [ ] Status text displays
- [ ] Browser opens on button click
- [ ] ESC key exits fullscreen
- [ ] Application closes properly
- [ ] No memory leaks (check Task Manager)

### Automated Testing (Future)

```bash
# Add test executable to CMakeLists.txt
add_executable(genji-tests tests/test_main.cpp)
target_link_libraries(genji-tests PRIVATE catch2)

# Run tests
ctest --verbose
```

## Continuous Integration

### GitHub Actions Workflow

```yaml
# .github/workflows/build.yml
name: Build Genji

on: [push, pull_request]

jobs:
  build:
    runs-on: windows-2022
    steps:
      - uses: actions/checkout@v2
      - uses: ilammy/msvc-dev-cmd@v1
      
      - name: Install vcpkg
        run: |
          git clone https://github.com/Microsoft/vcpkg.git ${{ runner.temp }}\vcpkg
          & "${{ runner.temp }}\vcpkg\bootstrap-vcpkg.bat"
      
      - name: Build
        env:
          VCPKG_ROOT: ${{ runner.temp }}\vcpkg
        run: build.cmd Release
      
      - name: Upload artifact
        uses: actions/upload-artifact@v2
        with:
          name: genji-monogatari
          path: build/Release/genji-monogatari.exe
```

## Code Organization

```
src/
├── main.cpp                    # Entry point
├── ui/                         # User interface
│   ├── MainFrame.h
│   └── MainFrame.cpp
└── snowflake/                  # Snowflake integration
    ├── SnowflakeConnection.h
    └── SnowflakeConnection.cpp
```

Add more as needed:
- `src/database/` - Local database operations
- `src/config/` - Configuration management
- `src/network/` - Network utilities
- `src/utils/` - Common utilities

## Environment Variables

Set for build configuration:

```bash
# Set vcpkg root (optional if in default location)
set VCPKG_ROOT=C:\vcpkg

# Set build parallelism (optional)
set CMAKE_BUILD_PARALLEL_LEVEL=4

# Enable verbose output
set CMAKE_VERBOSE_MAKEFILE=ON
```

## Useful Commands

```bash
# View all available targets
cmake --build build --target help

# Build specific target
cmake --build build --config Release --target genji-monogatari

# Clean build artifacts
cmake --build build --target clean

# Install (if configured)
cmake --install build --config Release
```

## Resources

- CMake documentation: https://cmake.org/cmake/help/latest/
- wxWidgets manual: https://docs.wxwidgets.org/
- vcpkg docs: https://github.com/Microsoft/vcpkg/tree/master/docs
- Modern C++: https://isocpp.org/

## Next Steps

1. Run `build.cmd Release` to verify setup
2. Launch `build\Release\genji-monogatari.exe`
3. Test Snowflake connection
4. Read README.md for feature details
5. Explore source code in `src/`

Happy coding! 🚀
