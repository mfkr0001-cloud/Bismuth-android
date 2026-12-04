#define GLAD_API_CALL
#include "gl.hpp"

#if defined(__ANDROID__) || defined(ANDROID)
#include <EGL/egl.h>
#endif

struct CastableFuncPtr {
    void* ptr;

    template <typename T>
    operator T() {
        return (T)ptr;
    }
};

static bool loaded = false;

inline void* glGetProcAddressRaw(const char* name) {
#if defined(__ANDROID__) || defined(ANDROID)
    return (void*)eglGetProcAddress(name);
#elif defined(GEODE_IS_WINDOWS)
    return (void*)wglGetProcAddress(name);
#else
    (void)name;
    return nullptr;
#endif
}

inline CastableFuncPtr glGetProcAddress(const char* name) {
    return (CastableFuncPtr)glGetProcAddressRaw(name);
}

bool hasLoadedNewerOpenGLFunctions() {
    return loaded;
}

void loadNewerOpenGLFunctions() {
    glMultiDrawElementsIndirect = glGetProcAddress("glMultiDrawElementsIndirect");
    glMultiDrawArraysIndirect = glGetProcAddress("glMultiDrawArraysIndirect");
    glDispatchCompute = glGetProcAddress("glDispatchCompute");
    glSpecializeShader = glGetProcAddress("glSpecializeShader");
    glGetProgramResourceIndex = glGetProcAddress("glGetProgramResourceIndex");
    glShaderStorageBlockBinding = glGetProcAddress("glShaderStorageBlockBinding");

    loaded = true;
}
#if defined(__ANDROID__) || defined(ANDROID)
namespace {
template <typename T>
T getEGLProc(const char* name) {
    return reinterpret_cast<T>(eglGetProcAddress(name));
}
}

void bismuthGLBindBufferBase(GLenum target, GLuint index, GLuint buffer) {
    static auto proc = getEGLProc<void (*)(GLenum, GLuint, GLuint)>("glBindBufferBase");
    if (proc) proc(target, index, buffer);
}

void bismuthGLBindBufferRange(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size) {
    static auto proc = getEGLProc<void (*)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr)>("glBindBufferRange");
    if (proc) proc(target, index, buffer, offset, size);
}

void bismuthGLGenVertexArrays(GLsizei count, GLuint* arrays) {
    static auto proc = getEGLProc<void (*)(GLsizei, GLuint*)>("glGenVertexArrays");
    if (!proc) proc = getEGLProc<void (*)(GLsizei, GLuint*)>("glGenVertexArraysOES");
    if (proc) proc(count, arrays);
    else for (GLsizei i = 0; i < count; ++i) arrays[i] = 0;
}

void bismuthGLBindVertexArray(GLuint array) {
    static auto proc = getEGLProc<void (*)(GLuint)>("glBindVertexArray");
    if (!proc) proc = getEGLProc<void (*)(GLuint)>("glBindVertexArrayOES");
    if (proc) proc(array);
}

void bismuthGLDeleteVertexArrays(GLsizei count, const GLuint* arrays) {
    static auto proc = getEGLProc<void (*)(GLsizei, const GLuint*)>("glDeleteVertexArrays");
    if (!proc) proc = getEGLProc<void (*)(GLsizei, const GLuint*)>("glDeleteVertexArraysOES");
    if (proc) proc(count, arrays);
}

void bismuthGLFlushMappedBufferRange(GLenum target, GLintptr offset, GLsizeiptr length) {
    static auto proc = getEGLProc<void (*)(GLenum, GLintptr, GLsizeiptr)>("glFlushMappedBufferRange");
    if (proc) proc(target, offset, length);
}
#endif
