// gl_caps.h - what the current GL context can do beyond OpenGL ES 2.0.
//
// The games were written for ES 2.0 and run unchanged on desktop GL 3.3 core,
// ES 3.x and ES 2.0. Only a few presentation and state-save paths reach past
// ES 2.0 (VAOs, sampler objects, separate read/draw framebuffers, pixel buffer
// objects, sized formats); they consult this before doing so. Call
// refreshGLCaps() after loading GL functions for a new context.
#pragma once

#include <glad/gl.h>

#include <cstring>

namespace neon::gl {

struct Caps {
    bool es = false;            // OpenGL ES context
    bool es2 = false;           // OpenGL ES 2.x: no GL 3 / ES 3 entry points or enums
    bool npot = true;           // REPEAT/mipmaps on non-power-of-two textures
    bool packedDepthStencil = true;
    bool vertexArrays = true;   // glGenVertexArrays & co. are usable
    bool samplers = true;       // glBindSampler is usable
    bool gl3 = true;            // READ/DRAW framebuffer targets, PBO targets, sized formats
};

inline Caps &capsStorage() {
    static Caps caps;
    return caps;
}

inline bool hasExtension(const char *name) {
    const char *list = reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS));
    if (!list) // Core profiles only expose glGetStringi; they need no ES 2 extensions.
        return false;
    const size_t length = std::strlen(name);
    for (const char *p = std::strstr(list, name); p; p = std::strstr(p + 1, name))
        if ((p == list || p[-1] == ' ') && (p[length] == ' ' || p[length] == '\0'))
            return true;
    return false;
}

inline const Caps &refreshGLCaps() {
    Caps caps;
    const char *version = reinterpret_cast<const char *>(glGetString(GL_VERSION));
    caps.es = version && std::strncmp(version, "OpenGL ES", 9) == 0;
    if (caps.es) {
        const char *number = version + 9;
        while (*number && (*number < '0' || *number > '9'))
            ++number;
        caps.es2 = *number && *number < '3';
    }
    if (caps.es2) {
        caps.gl3 = false;
        caps.npot = hasExtension("GL_OES_texture_npot") || hasExtension("GL_ARB_texture_non_power_of_two");
        caps.packedDepthStencil = hasExtension("GL_OES_packed_depth_stencil");
        caps.vertexArrays = false;
        caps.samplers = false;
    } else {
        caps.vertexArrays = glad_glGenVertexArrays != nullptr;
        caps.samplers = glad_glBindSampler != nullptr;
    }
    capsStorage() = caps;
    return capsStorage();
}

inline const Caps &caps() {
    return capsStorage();
}

inline bool isPowerOfTwo(int v) {
    return v > 0 && (v & (v - 1)) == 0;
}

// ES 2.0 without GL_OES_texture_npot treats REPEAT on a non-power-of-two
// texture as incomplete (it samples black). Clamp there instead.
inline int safeWrap(int wrap, int width, int height) {
    if (caps().npot || (isPowerOfTwo(width) && isPowerOfTwo(height)))
        return wrap;
    return GL_CLAMP_TO_EDGE;
}

// The framebuffer bound for drawing, and its rebind. On ES 2 there is a
// single framebuffer binding; elsewhere read and draw are restored separately.
struct FramebufferBinding {
    GLint read = 0, draw = 0;
    static FramebufferBinding current() {
        FramebufferBinding b;
        if (caps().gl3) {
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &b.read);
            glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &b.draw);
        } else {
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &b.draw);
            b.read = b.draw;
        }
        return b;
    }
    void restore() const {
        if (caps().gl3) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, GLuint(read));
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, GLuint(draw));
        } else
            glBindFramebuffer(GL_FRAMEBUFFER, GLuint(draw));
    }
};

} // namespace neon::gl
