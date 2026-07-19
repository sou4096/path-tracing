#include "Application.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
std::string shaderPath(const char* fileName) {
    return std::string("shaders/") + fileName;
}

void printGlString(GLenum name, const char* label) {
    const GLubyte* value = glGetString(name);
    std::cout << label << ": " << (value ? reinterpret_cast<const char*>(value) : "<unavailable>") << '\n';
}
}

Application& Application::instance() {
    static Application application;
    return application;
}

int Application::run(int argc, char** argv) {
    if (!initializeOpenGL(argc, argv) || !validateCapabilities() || !initializeComputeBaseline()) {
        std::cerr << "Luminous Loop initialization failed. See messages above.\n";
        shutdown();
        return EXIT_FAILURE;
    }

    initialized_ = true;
    std::cout << "Phase 1 baseline ready: OpenGL 4.3 compute output at 640x360.\n";
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--smoke-test") {
            render();
            std::cout << "Smoke test completed successfully.\n";
            shutdown();
            return EXIT_SUCCESS;
        }
    }
    glutMainLoop();
    shutdown();
    return EXIT_SUCCESS;
}

bool Application::initializeOpenGL(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitContextVersion(4, 3);
    glutInitContextProfile(GLUT_CORE_PROFILE);
    glutInitContextFlags(GLUT_FORWARD_COMPATIBLE);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(windowWidth_, windowHeight_);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    if (glutCreateWindow("Luminous Loop - Phase 1 Compute Baseline") <= 0) {
        std::cerr << "[OpenGL] FreeGLUT failed to create an OpenGL 4.3 window.\n";
        return false;
    }

    glewExperimental = GL_TRUE;
    const GLenum glewResult = glewInit();
    // GLEW may emit GL_INVALID_ENUM while probing a core context.
    glGetError();
    if (glewResult != GLEW_OK) {
        std::cerr << "[OpenGL] GLEW initialization failed: " << glewGetErrorString(glewResult) << '\n';
        return false;
    }

    printGlString(GL_VENDOR, "GL_VENDOR");
    printGlString(GL_RENDERER, "GL_RENDERER");
    printGlString(GL_VERSION, "GL_VERSION");
    printGlString(GL_SHADING_LANGUAGE_VERSION, "GL_SHADING_LANGUAGE_VERSION");

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutCloseFunc(closeCallback);
    return true;
}

bool Application::validateCapabilities() const {
    if (!GLEW_VERSION_4_3) {
        std::cerr << "[OpenGL] OpenGL 4.3 is required (compute shaders and SSBOs).\n";
        return false;
    }
    GLint imageUnits = 0;
    GLint ssboBindings = 0;
    GLint maxInvocations = 0;
    glGetIntegerv(GL_MAX_IMAGE_UNITS, &imageUnits);
    glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &ssboBindings);
    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &maxInvocations);
    if (imageUnits < 1 || ssboBindings < 1 || maxInvocations < 64) {
        std::cerr << "[OpenGL] Insufficient compute support: imageUnits=" << imageUnits
                  << ", ssboBindings=" << ssboBindings
                  << ", maxInvocations=" << maxInvocations << '\n';
        return false;
    }
    return true;
}

bool Application::initializeComputeBaseline() {
    if (!computeProgram_.load({{GL_COMPUTE_SHADER, shaderPath("solid.comp")}})) return false;
    if (!displayProgram_.load({
            {GL_VERTEX_SHADER, shaderPath("fullscreen.vert")},
            {GL_FRAGMENT_SHADER, shaderPath("display.frag")}})) return false;

    glGenTextures(1, &outputTexture_);
    glBindTexture(GL_TEXTURE_2D, outputTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32F, kRenderWidth, kRenderHeight);
    if (!glIsTexture(outputTexture_)) {
        std::cerr << "[OpenGL] Floating-point output texture creation failed.\n";
        return false;
    }

    glGenVertexArrays(1, &fullscreenVao_);
    if (!fullscreenVao_) {
        std::cerr << "[OpenGL] Fullscreen VAO creation failed.\n";
        return false;
    }

    computeProgram_.use();
    glBindImageTexture(0, outputTexture_, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glDispatchCompute((kRenderWidth + 7) / 8, (kRenderHeight + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "[OpenGL] Compute baseline failed with error 0x" << std::hex << error << std::dec << '\n';
        return false;
    }
    return true;
}

void Application::shutdown() {
    if (fullscreenVao_) glDeleteVertexArrays(1, &fullscreenVao_);
    if (outputTexture_) glDeleteTextures(1, &outputTexture_);
    fullscreenVao_ = 0;
    outputTexture_ = 0;
    initialized_ = false;
}

void Application::render() {
    glViewport(0, 0, windowWidth_, windowHeight_);
    glClearColor(0.005f, 0.008f, 0.025f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    displayProgram_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, outputTexture_);
    glUniform1i(displayProgram_.uniform("uImage"), 0);
    glUniform2f(displayProgram_.uniform("uWindowSize"), static_cast<float>(windowWidth_), static_cast<float>(windowHeight_));
    glBindVertexArray(fullscreenVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glutSwapBuffers();
}

void Application::resize(int width, int height) {
    windowWidth_ = width > 1 ? width : 1;
    windowHeight_ = height > 1 ? height : 1;
    glutPostRedisplay();
}

void Application::keyboard(unsigned char key, int, int) {
    if (key == 27) glutLeaveMainLoop();
}

void Application::displayCallback() { instance().render(); }
void Application::reshapeCallback(int width, int height) { instance().resize(width, height); }
void Application::keyboardCallback(unsigned char key, int x, int y) { instance().keyboard(key, x, y); }
void Application::closeCallback() { instance().initialized_ = false; }
