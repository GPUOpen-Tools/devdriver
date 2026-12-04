# RouterCore regression tests

This standalone, hardware-free target uses in-memory transports and the real
RouterCore and platform sources. It currently requires Windows, MSVC, CMake
and Ninja. From an x64 Visual Studio developer command prompt:

```powershell
cmake -S apis\ddRouter\tests -B <build-directory> -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build <build-directory>
ctest --test-dir <build-directory> --output-on-failure
```

Both assertion-enabled and assertion-disabled variants run. The removed
transport case models the map removal between the transport snapshot and
client insertion; it is not a race-detector test.
