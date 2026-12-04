#include "common.hpp"
#include "Geode/cocos/CCDirector.h"
#include "renderer/Buffer.hpp"
#include <string_view>
#include <cstdio>

#if defined(__ANDROID__) || defined(ANDROID)
#include <EGL/egl.h>
#endif

using namespace geode::prelude;

std::chrono::steady_clock::time_point modStartTime;

$on_mod(Loaded) {
    modStartTime = std::chrono::high_resolution_clock::now();
}

std::string byteSizeToString(usize size) {
    std::string unit = "B";
    double dsize = size;
    if (dsize > 1000.0) { dsize /= 1000.0; unit = "kB"; }
    if (dsize > 1000.0) { dsize /= 1000.0; unit = "MB"; }
    return fmt::format("{:.3f}{}", dsize, unit);
}

bool isOpenGLAtLeastVersion(u32 major, u32 minor) {
    const auto* versionString = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    if (!versionString)
        return false;

    // Drivers commonly return strings like:
    // "OpenGL ES 3.2 v1.r49p1-..." (Android/Mali)
    // "4.6.0 NVIDIA ..." (desktop OpenGL)
    // Do not use VersionInfo::parse here: some driver version strings omit
    // the patch component, and rejecting "3.2" incorrectly disables GLES.
    const char* numericVersion = versionString;
    while (*numericVersion && (*numericVersion < '0' || *numericVersion > '9'))
        ++numericVersion;

    unsigned int detectedMajor = 0;
    unsigned int detectedMinor = 0;
    if (std::sscanf(numericVersion, "%u.%u", &detectedMajor, &detectedMinor) != 2)
        return false;

    if (detectedMajor != major)
        return detectedMajor > major;
    return detectedMinor >= minor;
}

bool hasRequiredGraphicsAPI() {
#if defined(GEODE_IS_ANDROID) || defined(__ANDROID__) || defined(ANDROID)
    // OpenGL ES 3.1 provides compute shaders, SSBOs and indirect drawing.
    return isOpenGLAtLeastVersion(3, 1);
#else
    return isOpenGLAtLeastVersion(4, 3);
#endif
}

using ProcGlObjectLabel = void(*)(GLenum, GLuint, GLsizei, const char*);

ProcGlObjectLabel glObjectLabelProc = nullptr;

void glObjectLabel(GLenum id, GLuint name, GLsizei length, const char* label) {
#if defined(__ANDROID__) || defined(ANDROID)
    if (!glObjectLabelProc)
        glObjectLabelProc = (ProcGlObjectLabel)eglGetProcAddress("glObjectLabel");
#elif defined(GEODE_WINDOWS)
    if (!glObjectLabelProc)
        glObjectLabelProc = (ProcGlObjectLabel)wglGetProcAddress("glObjectLabel");
#endif
    if (glObjectLabelProc)
        glObjectLabelProc(id, name, length, label);
}

static float fullscreenQuad[] = {
    -1.0, -1.0,
    -1.0,  1.0,
     1.0,  1.0,
    -1.0, -1.0,
     1.0,  1.0,
     1.0, -1.0
};

u32 fullscreenQuadVAO = 0;
UPtr<Buffer> fullscreenQuadVBO = nullptr;

void drawFullscreenQuad() {
    if (!fullscreenQuadVAO) {
        if (!fullscreenQuadVBO)
            fullscreenQuadVBO = Buffer::createStaticDraw("Fullscreen quad buffer", fullscreenQuad, sizeof(fullscreenQuad));

        glGenVertexArrays(1, &fullscreenQuadVAO);
        glBindVertexArray(fullscreenQuadVAO);
        fullscreenQuadVBO->bindAs(GL_ARRAY_BUFFER);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, (void*)0);
        glEnableVertexAttribArray(0);
    }

    glBindVertexArray(fullscreenQuadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

#include <Geode/modify/CCDirector.hpp>
class $modify(CommonCCDirector, CCDirector) {
    void purgeDirector() {
        if (fullscreenQuadVAO)
            glDeleteVertexArrays(1, &fullscreenQuadVAO);
        
        fullscreenQuadVAO = 0;
        fullscreenQuadVBO = nullptr;

        CCDirector::purgeDirector();
    }
};

std::optional<std::string> readResourceFile(const fs::path& path) {
    auto resourcePath = std::filesystem::path(Mod::get()->getResourcesDir().string()) / path;
    std::ifstream t(resourcePath);
    if (!t.is_open())
        return std::nullopt;

    t.seekg(0, std::ios::end);
    size_t size = t.tellg();
    std::string buffer(size, ' ');
    t.seekg(0);
    t.read(buffer.data(), size);
    t.close();

    return buffer;
}
