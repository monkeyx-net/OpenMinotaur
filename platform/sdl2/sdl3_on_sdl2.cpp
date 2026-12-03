// sdl3_on_sdl2.cpp - SDL2 implementations behind sdl3_on_sdl2.h.
#define MINO_SDL3_ON_SDL2_IMPLEMENTATION
#include "sdl3_on_sdl2.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

struct MinoAudioStream {};

namespace mino_sdl2 {
namespace {

std::deque<MinoEvent> &pushed() {
    static std::deque<MinoEvent> queue;
    return queue;
}

// Returns false for SDL2 events the shell does not consume.
bool translate(const SDL_Event &in, MinoEvent &out) {
    std::memset(&out, 0, sizeof out);
    out.common.timestamp = Uint64(in.common.timestamp) * 1000000u;
    switch (in.type) {
    case SDL_QUIT:
    case SDL_RENDER_DEVICE_RESET:
    case SDL_APP_WILLENTERBACKGROUND:
    case SDL_APP_DIDENTERFOREGROUND:
        out.type = in.type;
        return true;
    case SDL_KEYDOWN:
        out.key.type = in.type;
        out.key.windowID = in.key.windowID;
        out.key.key = in.key.keysym.sym;
        out.key.scancode = in.key.keysym.scancode;
        out.key.mod = in.key.keysym.mod;
        out.key.down = true;
        out.key.repeat = in.key.repeat != 0;
        return true;
    case SDL_WINDOWEVENT:
        out.window.windowID = in.window.windowID;
        out.window.data1 = in.window.data1;
        out.window.data2 = in.window.data2;
        switch (in.window.event) {
        case SDL_WINDOWEVENT_RESIZED:
            out.type = MINO_EVENT_WINDOW_RESIZED;
            return true;
        case SDL_WINDOWEVENT_SIZE_CHANGED:
            out.type = MINO_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
            return true;
        case SDL_WINDOWEVENT_MINIMIZED:
            out.type = MINO_EVENT_WINDOW_MINIMIZED;
            return true;
        case SDL_WINDOWEVENT_RESTORED:
            out.type = MINO_EVENT_WINDOW_RESTORED;
            return true;
        default:
            return false;
        }
    case SDL_FINGERDOWN:
    case SDL_FINGERUP:
    case SDL_FINGERMOTION:
        out.tfinger.type = in.type;
        out.tfinger.windowID = in.tfinger.windowID;
        out.tfinger.touchID = in.tfinger.touchId;
        out.tfinger.fingerID = in.tfinger.fingerId;
        out.tfinger.x = in.tfinger.x;
        out.tfinger.y = in.tfinger.y;
        out.tfinger.dx = in.tfinger.dx;
        out.tfinger.dy = in.tfinger.dy;
        out.tfinger.pressure = in.tfinger.pressure;
        return true;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        out.button.type = in.type;
        out.button.windowID = in.button.windowID;
        out.button.which = in.button.which;
        out.button.button = in.button.button;
        out.button.down = in.button.state == SDL_PRESSED;
        out.button.clicks = in.button.clicks;
        out.button.x = float(in.button.x);
        out.button.y = float(in.button.y);
        return true;
    case SDL_MOUSEMOTION:
        out.motion.type = in.type;
        out.motion.windowID = in.motion.windowID;
        out.motion.which = in.motion.which;
        out.motion.state = in.motion.state;
        out.motion.x = float(in.motion.x);
        out.motion.y = float(in.motion.y);
        out.motion.xrel = float(in.motion.xrel);
        out.motion.yrel = float(in.motion.yrel);
        return true;
    case SDL_CONTROLLERDEVICEADDED:
        // SDL2 reports a device index here; SDL3 an instance ID.
        out.gdevice.type = in.type;
        out.gdevice.which = SDL_JoystickGetDeviceInstanceID(in.cdevice.which);
        return out.gdevice.which >= 0;
    case SDL_CONTROLLERDEVICEREMOVED:
    case SDL_CONTROLLERDEVICEREMAPPED:
        out.gdevice.type = in.type;
        out.gdevice.which = in.cdevice.which;
        return true;
    default:
        return false;
    }
}

struct Watch {
    EventFilter filter;
    void *userdata;
};
std::vector<Watch *> &watches() {
    static std::vector<Watch *> list;
    return list;
}
int SDLCALL watchTrampoline(void *userdata, SDL_Event *event) {
    auto *watch = static_cast<Watch *>(userdata);
    MinoEvent translated;
    if (translate(*event, translated))
        watch->filter(watch->userdata, &translated);
    return 1;
}

enum class LabelStyle { Auto, Xbox, Nintendo, PlayStation };
LabelStyle labelOverride() {
    const char *value = SDL_getenv("MINO_PAD_LABELS");
    if (!value)
        return LabelStyle::Auto;
    if (!SDL_strcasecmp(value, "nintendo"))
        return LabelStyle::Nintendo;
    if (!SDL_strcasecmp(value, "playstation"))
        return LabelStyle::PlayStation;
    if (!SDL_strcasecmp(value, "xbox"))
        return LabelStyle::Xbox;
    return LabelStyle::Auto;
}

} // namespace

// ---------------------------------------------------------------------------

bool init(Uint32 flags) {
    // Keep A/B/X/Y positional on Nintendo-style pads, matching SDL3's
    // south/east/west/north buttons. Prompts use buttonLabel() instead.
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    return SDL_Init(flags) == 0;
}
bool initSubSystem(Uint32 flags) {
    return SDL_InitSubSystem(flags) == 0;
}
Uint64 ticksNS() {
    static const Uint64 frequency = SDL_GetPerformanceFrequency();
    static const Uint64 start = SDL_GetPerformanceCounter();
    const Uint64 elapsed = SDL_GetPerformanceCounter() - start;
    return (elapsed / frequency) * 1000000000ull +
           (elapsed % frequency) * 1000000000ull / frequency;
}
void delayNS(Uint64 ns) {
    SDL_Delay(Uint32(ns / 1000000ull));
}

bool pollEvent(MinoEvent *event) {
    auto &queue = pushed();
    if (!queue.empty()) {
        if (event) {
            *event = queue.front();
            queue.pop_front();
        }
        return true;
    }
    SDL_Event raw;
    while (SDL_PollEvent(&raw)) {
        MinoEvent translated;
        if (!translate(raw, translated))
            continue;
        if (event)
            *event = translated;
        else
            queue.push_back(translated);
        return true;
    }
    return false;
}
bool pushEvent(const MinoEvent *event) {
    pushed().push_back(*event);
    return true;
}
bool addEventWatch(EventFilter filter, void *userdata) {
    auto *watch = new Watch{filter, userdata};
    watches().push_back(watch);
    SDL_AddEventWatch(watchTrampoline, watch);
    return true;
}
void removeEventWatch(EventFilter filter, void *userdata) {
    auto &list = watches();
    for (auto it = list.begin(); it != list.end();) {
        if ((*it)->filter == filter && (*it)->userdata == userdata) {
            SDL_DelEventWatch(watchTrampoline, *it);
            delete *it;
            it = list.erase(it);
        } else
            ++it;
    }
}

SDL_Window *createWindow(const char *title, int w, int h, Uint32 flags) {
    // Handheld launch scripts set MINO_FULLSCREEN=1. KMSDRM is always
    // fullscreen regardless; this covers X11/Wayland-based firmware.
    const char *fullscreen = SDL_getenv("MINO_FULLSCREEN");
    if (fullscreen && SDL_atoi(fullscreen) != 0)
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    return SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
}
bool windowSizeInPixels(SDL_Window *window, int *w, int *h) {
    SDL_GL_GetDrawableSize(window, w, h);
    return true;
}
float windowPixelDensity(SDL_Window *window) {
    int points = 0, pixels = 0, unused = 0;
    SDL_GetWindowSize(window, &points, &unused);
    SDL_GL_GetDrawableSize(window, &pixels, &unused);
    return points > 0 && pixels > 0 ? float(pixels) / float(points) : 1.0f;
}
SDL_TouchID *touchDevices(int *count) {
    const int n = std::max(SDL_GetNumTouchDevices(), 0);
    auto *list = static_cast<SDL_TouchID *>(SDL_calloc(size_t(n) + 1, sizeof(SDL_TouchID)));
    for (int i = 0; list && i < n; ++i)
        list[i] = SDL_GetTouchDevice(i);
    if (count)
        *count = list ? n : 0;
    return list;
}
bool hasKeyboard() {
    // SDL2 cannot enumerate keyboards. Handheld scripts map pads to keys via
    // gptokeyb, so a keyboard is always assumed (it only affects menu focus).
    return true;
}

// ------------------------------------------------------------------ audio --

namespace {
struct AudioStream : MinoAudioStream {
    SDL_AudioDeviceID device = 0;
    MinoAudioStreamCallback callback = nullptr;
    void *userdata = nullptr;
    Uint8 *out = nullptr;
    int outLen = 0, outPos = 0;
};
void SDLCALL audioTrampoline(void *userdata, Uint8 *stream, int len) {
    auto *s = static_cast<AudioStream *>(userdata);
    s->out = stream;
    s->outLen = len;
    s->outPos = 0;
    s->callback(s->userdata, s, len, len);
    if (s->outPos < len)
        std::memset(stream + s->outPos, 0, size_t(len - s->outPos));
    s->out = nullptr;
    s->outLen = s->outPos = 0;
}
} // namespace

MinoAudioStream *openAudioDeviceStream(Uint32, const MinoAudioSpec *spec,
                                       MinoAudioStreamCallback callback, void *userdata) {
    auto *s = new AudioStream;
    s->callback = callback;
    s->userdata = userdata;
    SDL_AudioSpec want{};
    want.freq = spec->freq;
    want.format = spec->format;
    want.channels = Uint8(spec->channels);
    // Small enough for responsive effects, large enough for slow handheld cores.
    want.samples = 1024;
    if (const char *samples = SDL_getenv("MINO_AUDIO_SAMPLES"))
        want.samples = Uint16(std::clamp(SDL_atoi(samples), 256, 8192));
    want.callback = audioTrampoline;
    want.userdata = s;
    SDL_AudioSpec have{};
    // No allowed changes: SDL2 converts to whatever the hardware needs.
    s->device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!s->device) {
        delete s;
        return nullptr;
    }
    return s;
}
bool putAudioStreamData(MinoAudioStream *stream, const void *buf, int len) {
    auto *s = static_cast<AudioStream *>(stream);
    if (!s || !s->out || len < 0)
        return false;
    const int count = std::min(len, s->outLen - s->outPos);
    std::memcpy(s->out + s->outPos, buf, size_t(count));
    s->outPos += count;
    return count == len;
}
bool resumeAudioStreamDevice(MinoAudioStream *stream) {
    SDL_PauseAudioDevice(static_cast<AudioStream *>(stream)->device, 0);
    return true;
}
bool lockAudioStream(MinoAudioStream *stream) {
    SDL_LockAudioDevice(static_cast<AudioStream *>(stream)->device);
    return true;
}
bool unlockAudioStream(MinoAudioStream *stream) {
    SDL_UnlockAudioDevice(static_cast<AudioStream *>(stream)->device);
    return true;
}
void destroyAudioStream(MinoAudioStream *stream) {
    auto *s = static_cast<AudioStream *>(stream);
    if (!s)
        return;
    SDL_CloseAudioDevice(s->device); // waits for a running callback
    delete s;
}

// ---------------------------------------------------------------- gamepad --

SDL_JoystickID *gamepads(int *count) {
    const int n = std::max(SDL_NumJoysticks(), 0);
    auto *list = static_cast<SDL_JoystickID *>(SDL_calloc(size_t(n) + 1, sizeof(SDL_JoystickID)));
    int found = 0;
    for (int i = 0; list && i < n; ++i)
        if (SDL_IsGameController(i))
            list[found++] = SDL_JoystickGetDeviceInstanceID(i);
    if (count)
        *count = found;
    return list;
}
SDL_GameController *openGamepad(SDL_JoystickID instance) {
    for (int i = 0; i < SDL_NumJoysticks(); ++i)
        if (SDL_JoystickGetDeviceInstanceID(i) == instance)
            return SDL_IsGameController(i) ? SDL_GameControllerOpen(i) : nullptr;
    return nullptr;
}
MinoGamepadButtonLabel buttonLabel(SDL_GameController *pad, SDL_GameControllerButton button) {
    LabelStyle style = labelOverride();
    if (style == LabelStyle::Auto) {
        switch (SDL_GameControllerGetType(pad)) {
        case SDL_CONTROLLER_TYPE_PS3:
        case SDL_CONTROLLER_TYPE_PS4:
        case SDL_CONTROLLER_TYPE_PS5:
            style = LabelStyle::PlayStation;
            break;
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
            style = LabelStyle::Nintendo;
            break;
        default:
            style = LabelStyle::Xbox;
            break;
        }
    }
    // Positional order: south, east, west, north.
    static const MinoGamepadButtonLabel labels[3][4] = {
        {MINO_LABEL_A, MINO_LABEL_B, MINO_LABEL_X, MINO_LABEL_Y},
        {MINO_LABEL_B, MINO_LABEL_A, MINO_LABEL_Y, MINO_LABEL_X},
        {MINO_LABEL_CROSS, MINO_LABEL_CIRCLE, MINO_LABEL_SQUARE, MINO_LABEL_TRIANGLE},
    };
    if (button < SDL_CONTROLLER_BUTTON_A || button > SDL_CONTROLLER_BUTTON_Y)
        return MINO_LABEL_UNKNOWN;
    const int row = style == LabelStyle::Nintendo ? 1 : style == LabelStyle::PlayStation ? 2 : 0;
    return labels[row][int(button) - int(SDL_CONTROLLER_BUTTON_A)];
}

// ---------------------------------------------------------------- sensors --

int *sensors(int *count) {
    const int n = std::max(SDL_NumSensors(), 0);
    auto *list = static_cast<int *>(SDL_calloc(size_t(n) + 1, sizeof(int)));
    for (int i = 0; list && i < n; ++i)
        list[i] = i;
    if (count)
        *count = list ? n : 0;
    return list;
}
bool sensorData(SDL_Sensor *sensor, float *data, int count) {
    return SDL_SensorGetData(sensor, data, count) == 0;
}

// ------------------------------------------------------------------ files --

bool createDirectory(const char *path) {
    // SDL3 creates missing parents and succeeds when the directory exists.
    std::string p = path ? path : "";
    while (p.size() > 1 && (p.back() == '/' || p.back() == '\\'))
        p.pop_back();
    if (p.empty())
        return false;
    for (size_t i = 1; i <= p.size(); ++i) {
        if (i != p.size() && p[i] != '/' && p[i] != '\\')
            continue;
        const std::string part = p.substr(0, i);
#ifdef _WIN32
        const int rc = _mkdir(part.c_str());
#else
        const int rc = mkdir(part.c_str(), 0755);
#endif
        if (rc != 0 && errno != EEXIST) {
            SDL_SetError("Couldn't create directory '%s': %s", part.c_str(), std::strerror(errno));
            return false;
        }
    }
    return true;
}

} // namespace mino_sdl2
