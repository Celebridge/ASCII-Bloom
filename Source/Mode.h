#pragma once

// Values are also used by the preview command and stored in user preferences.
enum class Mode : int { Butterfly=0, Rain=1, BlackHole=2 };
constexpr int orbitSeconds = 16;

// One tick per frame at half speed, two at standard, three at 1.5x.
constexpr int orbitTicksPerSecond = 48;
constexpr int orbitTicks = orbitSeconds*orbitTicksPerSecond;

// Scene-independent emphasis. A scene decides how to interpret these values.
struct Atmosphere { float lift=0, quiet=0, wake=0, progress=0; };
