#pragma once
// The cooker and the Metal loader agree on the row layout. The shader
// samples only within the bounds of each strip (including its half texels).
namespace trainAtlas {
inline constexpr int width=1280, height=1664, channels=4;
inline constexpr int size=width*height*channels;
}
