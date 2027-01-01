# Windows test launcher

Copy this directory unchanged. Build out of tree with CMake 4.4.1 or later
and a Windows host toolchain (MinGW GCC, MSVC or Clang-cl). Run CTest
through a private launcher. The standalone consumer verifies a real console
buffer and the first visible application window on its own private desktop.

```cmd
cmake -S . -B out -G Ninja -DCMAKE_C_COMPILER=cl
cmake --build out
out\test-launcher.exe ctest --test-dir out --output-on-failure
```

Start the outer driver without a visible console. Invoke the launcher
directly with the executable path and its arguments. It forwards the raw
command tail, cwd, inheritable standard streams and exit code. Use
--desktop-name alone to report the calling desktop. A console probe can
use --private-console as its own argument with test_private_console.
Reserve --private-geometry for native resize probes that require a real HWND.
These use a hidden console on the private desktop from creation. Never use
that mode for GUI applications because it overrides the first ShowWindow.
The C interface also launches native products without stream redirection.
Use test_private_attach only from an isolated probe, detach after use,
close owned process and desktop handles and enforce the scenario timeout.

The launcher joins a non-inheritable kill-on-close job before spawning.
Descendants cannot outlive that job. Use a process-tree supervisor outside
the launcher for cancellation and shorter deadlines. The launcher has a
three-hour outer bound and reports wait failure or deadline as 124.
Never switch desktops. A windowless console can have no HWND.
No user Terminal preferences or desktop settings are changed.

For script mode include bootstrap.cmake and call test_launcher(output cache)
with an absolute host cache directory. TEST_LAUNCHER_CC selects the host
compiler independently of the program under test. Run MSVC and clang-cl
from their developer environment. Keep this package out of product installs.
