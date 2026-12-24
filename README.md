# AI-Project-for-AA-checking

`aacheck` is a Windows x64 console diagnostic for running games and local GPU capabilities. It does not inject into, modify, or launch games.

## Build and test

Run the platform-independent logic tests with CMake and a C++17 compiler:

```sh
cmake -S . -B build-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-native
ctest --test-dir build-native --output-on-failure
```

Cross-compile the standalone Windows executable with MinGW-w64:

```sh
cmake -S . -B build-windows -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++
cmake --build build-windows
```

The executable is written to `build-windows/aacheck.exe` and is statically linked against the GCC runtime. It still uses normal Windows system libraries.

## Use

```text
aacheck.exe
aacheck.exe --pid 1234
aacheck.exe --name game
```

The tool prints GPU capabilities and each accessible process with a detectable graphics API. API detection covers DirectX 9, DirectX 10/11, DirectX 12, Vulkan, and OpenGL, covering the API generations used by games from 2007 through 2026.

## Limitations

- Module-based API detection is heuristic; launchers can load additional graphics libraries.
- MSAA is always a game/driver feature and cannot be added by this diagnostic.
- SMAA and MLAA are reported as potentially addable through external post-processing when the detected API and shader level make that plausible.
- SSAA means forced supersampling through an external tool. It is reported as unknown for DirectX 9 because resolution forcing is not assumed to work there.
- Protected processes, inaccessible modules, and unrecognized APIs produce warnings or `unknown` results rather than guarantees.
- GPU sample counts are informational and do not prove that a particular game exposes or supports them.
- The pure logic has unit tests. Win32 process and GPU adapters require integration testing on Windows.
