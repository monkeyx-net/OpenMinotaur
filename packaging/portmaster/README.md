# OpenMinotaur on PortMaster

Standalone OpenMinotaur games for PortMaster handhelds: Minotron 2112,
Minotaur Rescue, Goat Up, Caverns of Minos, Gridrunner, Gridrunner Classic,
Five a Day, Super Ox Wars, Deflex and Goat Up 2. Each is its own port. They
use SDL2 and render with the device's own OpenGL ES driver, so gl4es is not
needed.

## Graphics

The games were written for OpenGL ES 2.0, so their shaders run on any ES
driver as they are. When started with `--gles`, the game creates an ES 3
context if the GPU offers one (Mali-G31/G52 and most current handhelds), and
falls back to ES 2.0 (e.g. Mali-400/450). Where ES 2.0 lacks non-power-of-two
texture repeat, wrapping on render targets is clamped instead.

## Controls

The game reads the controller directly through SDL's GameController API,
using the mapping PortMaster supplies in `SDL_GAMECONTROLLERCONFIG`.
gptokeyb runs only for the exit hotkey.

Menu prompts name buttons Nintendo-style by default (A = east, B = south).
To change this, set `MINO_PAD_LABELS` to `xbox` or `playstation` in the
launch script.

## Saves

Scores, achievements and settings are stored in each port's `conf/` folder,
for example `gridrunner/conf/`.

## Environment variables

| Variable | Effect |
| --- | --- |
| `MINO_FULLSCREEN=1` | Use a fullscreen desktop window on X11/Wayland. |
| `MINO_PAD_LABELS` | `nintendo`, `xbox` or `playstation` button names. |
| `MINO_AUDIO_SAMPLES` | Audio buffer size in frames (default 1024). |

## Building

Run `packaging/portmaster/build.sh` on an aarch64 Linux system to build every
game, or name games to build only those (`build.sh gridrunner deflex`); see the
comments in that script. Each game gets `dist/portmaster/<game>.zip`. The list
of games and their titles is `games.txt`; launch scripts are generated from
`launcher.sh.in`. CMake options used:

- `MINO_STANDALONE_GAME=all`: build every standalone game (or name one).
- `MINO_SDL2=ON`: use the SDL2 shell (`platform/sdl2/`) instead of SDL3.
- `MINO_GLES2` (on by default with `MINO_SDL2`): allow the ES 2.0 fallback.

SDL2 needs to be 2.24 or newer at build time. At runtime, the SDL2 that ships
with the firmware is used.

## Redistribution

The packages embed the original game assets, which remain copyright
Llamasoft Ltd. The OpenMinotaur README notes that inclusion in that project is
not a general asset-reuse licence, so check with the rights holder before
submitting these ports to a public PortMaster repository.
