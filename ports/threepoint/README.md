# Pinedra Three Point

Pilotwings 64 can use this separate, experimental 125 MHz GPU image. Choose
**Texture filter → Three-point** in the game's settings at 125 MHz. Bilinear
is the default. The 100 MHz GPU setting and installations without this file
use the standard GPU. The choice takes effect on the next launch.

The core uses the regular Pinedra GL driver. It replaces bilinear sampling
within a mip level with three-point filtering. Nearest sampling, mip selection
and blending between levels are unchanged. All linear samples in the game
use the selected filter, including those in menus.

The image ran on two MiSTers and passed the upstream release constraints,
which check the GPU at 100 MHz. The actual 125 MHz setup check missed by
1.654 ns. If unstable, return to Bilinear or choose the 100 MHz GPU clock.

- [Release](https://github.com/Turbochop/pinedra-gpu/releases/tag/pw64-three-point-v1.6.3-1)
- [Corresponding source, build instructions and timing](https://github.com/Turbochop/pinedra-gpu/blob/pw64-three-point-v1.6.3-1/THREE-POINT.md)
- [GPL v3](https://github.com/Turbochop/pinedra-gpu/blob/pw64-three-point-v1.6.3-1/COPYING) and [notices](https://github.com/Turbochop/pinedra-gpu/blob/pw64-three-point-v1.6.3-1/NOTICE.md)
