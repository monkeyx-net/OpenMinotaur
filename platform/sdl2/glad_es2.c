/* glad_es2.c - the project's GL 3.3 glad loader, plus OpenGL ES 2.0 support.
 *
 * glad picks entry points by the context's version number. An ES 2.0 context
 * reports "2.0", so the generated loader would skip glGenFramebuffers and the
 * other framebuffer-object functions that desktop GL only added in 3.0 but
 * ES 2.0 has in core. mino_gladLoadGLES2Compat() loads those too, while
 * leaving GLAD_GL_VERSION_3_0 reporting the real version.
 *
 * This file replaces third_party/glad/src/gl.c in MINO_GLES2 builds.
 */
#include "../../third_party/glad/src/gl.c"

int mino_gladLoadGLES2Compat(GLADloadfunc load) {
    void *userptr = GLAD_GNUC_EXTENSION(void *) load;
    int version = gladLoadGL(load);
    if (!version)
        return 0;
    if (!GLAD_GL_VERSION_3_0) {
        GLAD_GL_VERSION_3_0 = 1;
        glad_gl_load_GL_VERSION_3_0(glad_gl_get_proc_from_userptr, userptr);
        GLAD_GL_VERSION_3_0 = 0;
    }
    return version;
}
