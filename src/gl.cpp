#define GLAD_API_CALL
#include "gl.hpp"

#if defined(__ANDROID__) || defined(ANDROID)
#include <EGL/egl.h>
#endif

struct CastableFuncPtr {
    void* ptr;

    template <typename T>
    operator T() {
        return reinterpret_cast<T>(ptr);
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
    return { glGetProcAddressRaw(name) };
}

#if defined(__ANDROID__) || defined(ANDROID)
namespace {
using ProcBindBufferBase = void (*)(GLenum, GLuint, GLuint);
using ProcBindBufferRange = void (*)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr);
using ProcGenVertexArrays = void (*)(GLsizei, GLuint*);
using ProcBindVertexArray = void (*)(GLuint);
using ProcDeleteVertexArrays = void (*)(GLsizei, const GLuint*);
using ProcFlushMappedBufferRange = void (*)(GLenum, GLintptr, GLsizeiptr);
using ProcDrawArraysIndirect = void (*)(GLenum, const void*);
using ProcMemoryBarrier = void (*)(GLbitfield);

ProcBindBufferBase procBindBufferBase = nullptr;
ProcBindBufferRange procBindBufferRange = nullptr;
ProcGenVertexArrays procGenVertexArrays = nullptr;
ProcBindVertexArray procBindVertexArray = nullptr;
ProcDeleteVertexArrays procDeleteVertexArrays = nullptr;
ProcFlushMappedBufferRange procFlushMappedBufferRange = nullptr;
ProcDrawArraysIndirect procDrawArraysIndirect = nullptr;
ProcMemoryBarrier procMemoryBarrier = nullptr;

template <typename T>
T getEGLProc(const char* name) {
    return reinterpret_cast<T>(eglGetProcAddress(name));
}

template <typename T>
T getEGLProcWithFallback(const char* coreName, const char* extensionName) {
    auto proc = getEGLProc<T>(coreName);
    if (!proc && extensionName)
        proc = getEGLProc<T>(extensionName);
    return proc;
}
}

static bool loadAndroidGLES31Functions() {
    procBindBufferBase = getEGLProc<ProcBindBufferBase>("glBindBufferBase");
    procBindBufferRange = getEGLProc<ProcBindBufferRange>("glBindBufferRange");
    procGenVertexArrays = getEGLProcWithFallback<ProcGenVertexArrays>("glGenVertexArrays", "glGenVertexArraysOES");
    procBindVertexArray = getEGLProcWithFallback<ProcBindVertexArray>("glBindVertexArray", "glBindVertexArrayOES");
    procDeleteVertexArrays = getEGLProcWithFallback<ProcDeleteVertexArrays>("glDeleteVertexArrays", "glDeleteVertexArraysOES");
    procFlushMappedBufferRange = getEGLProc<ProcFlushMappedBufferRange>("glFlushMappedBufferRange");
    procDrawArraysIndirect = getEGLProc<ProcDrawArraysIndirect>("glDrawArraysIndirect");
    procMemoryBarrier = getEGLProc<ProcMemoryBarrier>("glMemoryBarrier");

    // GLES has no core MultiDrawArraysIndirect or desktop
    // glShaderStorageBlockBinding entry point. Use one indirect draw per
    // command and explicit layout(binding=...) qualifiers in ESSL instead.
    glMultiDrawElementsIndirect = nullptr;
    glMultiDrawArraysIndirect = nullptr;
    glDispatchCompute = getEGLProc<PFNGLDISPATCHCOMPUTEPROC>("glDispatchCompute");
    glSpecializeShader = nullptr; // SPIR-V specialization is not required by the GLES path.
    glGetProgramResourceIndex = nullptr;
    glShaderStorageBlockBinding = nullptr;

    // Fail early instead of silently running with missing entry points.
    return procBindBufferBase && procBindBufferRange && procGenVertexArrays &&
        procBindVertexArray && procDeleteVertexArrays && procDrawArraysIndirect &&
        procMemoryBarrier && glDispatchCompute;
}

void bismuthGLBindBufferBase(GLenum target, GLuint index, GLuint buffer) {
    if (procBindBufferBase) procBindBufferBase(target, index, buffer);
}

void bismuthGLBindBufferRange(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size) {
    if (procBindBufferRange) procBindBufferRange(target, index, buffer, offset, size);
}

void bismuthGLGenVertexArrays(GLsizei count, GLuint* arrays) {
    if (procGenVertexArrays) procGenVertexArrays(count, arrays);
    else for (GLsizei i = 0; i < count; ++i) arrays[i] = 0;
}

void bismuthGLBindVertexArray(GLuint array) {
    if (procBindVertexArray) procBindVertexArray(array);
}

void bismuthGLDeleteVertexArrays(GLsizei count, const GLuint* arrays) {
    if (procDeleteVertexArrays) procDeleteVertexArrays(count, arrays);
}

void bismuthGLFlushMappedBufferRange(GLenum target, GLintptr offset, GLsizeiptr length) {
    if (procFlushMappedBufferRange) procFlushMappedBufferRange(target, offset, length);
}

void bismuthGLDrawArraysIndirect(GLenum mode, const void* indirect) {
    if (procDrawArraysIndirect) procDrawArraysIndirect(mode, indirect);
}

void bismuthGLMemoryBarrier(GLbitfield barriers) {
    if (procMemoryBarrier) procMemoryBarrier(barriers);
}
#endif

bool hasLoadedNewerOpenGLFunctions() {
    return loaded;
}

void loadNewerOpenGLFunctions() {
#if defined(__ANDROID__) || defined(ANDROID)
    loaded = loadAndroidGLES31Functions();
#else
    glMultiDrawElementsIndirect = glGetProcAddress("glMultiDrawElementsIndirect");
    glMultiDrawArraysIndirect = glGetProcAddress("glMultiDrawArraysIndirect");
    glDispatchCompute = glGetProcAddress("glDispatchCompute");
    glSpecializeShader = glGetProcAddress("glSpecializeShader");
    glGetProgramResourceIndex = glGetProcAddress("glGetProgramResourceIndex");
    glShaderStorageBlockBinding = glGetProcAddress("glShaderStorageBlockBinding");
    loaded = true;
#endif
}
