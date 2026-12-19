#pragma once
#include "core.hpp"
namespace watch {
inline constexpr char defaultConfig[]=R"MAWATCH(# Poll interval, in milliseconds
10000
# Number of distinct world executables (0 to 5)
1
# Monitor realmd? (0 or 1)
1
# One world executable basename per world, then the realm name if enabled
mangosd.exe
realmd.exe
# Show uptime (0 or 1)
1
# World crash excerpt lines (10 to 1000)
30
# Save a bounded crash excerpt? (0 or 1; requires exactly one world)
0
# Relative path to the server log
logs\Server.log
)MAWATCH";
struct ConsoleActions {bool show;bool hide;};
inline constexpr ConsoleActions consoleActions(bool requestedVisible){return {!requestedVisible,requestedVisible};}
}
