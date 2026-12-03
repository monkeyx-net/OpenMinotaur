#!/bin/bash
# PortMaster launcher for OpenMinotaur Gridrunner (SDL2, native OpenGL ES).

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/gridrunner"
CONFDIR="$GAMEDIR/conf"
BINARY="gridrunner.${DEVICE_ARCH}"

mkdir -p "$CONFDIR"
cd "$GAMEDIR" || exit 1
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export LD_LIBRARY_PATH="$GAMEDIR/libs.${DEVICE_ARCH}:$LD_LIBRARY_PATH"
# Fullscreen on X11/Wayland firmware (KMSDRM is always fullscreen).
export MINO_FULLSCREEN=1
# Button names in menus. Most PortMaster handhelds print A on the right
# (east) button; use xbox or playstation for other layouts.
export MINO_PAD_LABELS="${MINO_PAD_LABELS:-nintendo}"

# The game reads the controller itself; gptokeyb only provides the exit hotkey.
$GPTOKEYB "$BINARY" &
pm_platform_helper "$GAMEDIR/$BINARY"

# --gles: OpenGL ES 3, falling back to ES 2. No gl4es needed.
./"$BINARY" --gles --data-dir "$CONFDIR" \
  --window "${DISPLAY_WIDTH:-640}x${DISPLAY_HEIGHT:-480}"

pm_finish
