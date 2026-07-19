#include "Application.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {
constexpr double kFixedStep = 1.0 / 60.0;
constexpr int kMaxUpdatesPerFrame = 5;

std::string shaderPath(const char* fileName) { return std::string("shaders/") + fileName; }

void printGlString(GLenum name, const char* label) {
    const GLubyte* value = glGetString(name);
    std::cout << label << ": " << (value ? reinterpret_cast<const char*>(value) : "<unavailable>") << '\n';
}

const char* stateName(Game::State state) {
    switch (state) {
    case Game::State::Playing: return "PLAY";
    case Game::State::Paused: return "PAUSED";
    case Game::State::GameOver: return "GAME OVER";
    }
    return "UNKNOWN";
}
}

Application& Application::instance() {
    static Application application;
    return application;
}

int Application::run(int argc, char** argv) {
    if (!initializeOpenGL(argc, argv) || !validateCapabilities() || !initializeSystems()) {
        std::cerr << "Luminous Loop initialization failed. See messages above.\n";
        shutdown();
        return EXIT_FAILURE;
    }

    initialized_ = true;
    previousTime_ = std::chrono::steady_clock::now();
    std::cout << "Luminous Loop ready. Fixed update: 60 Hz, raster resolution: 640x360.\n";
    std::cout << "Controls: WASD/arrows move, Shift precision, Esc pause, right click menu.\n";
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--smoke-test") {
            for (int frame = 0; frame < 120; ++frame) game_.update(static_cast<float>(kFixedStep));
            render();
            togglePhotoMode();
            render();
            render();
            const GLenum error = glGetError();
            if (error != GL_NO_ERROR) {
                std::cerr << "[OpenGL] Smoke render failed with error 0x" << std::hex << error << std::dec << '\n';
                shutdown();
                return EXIT_FAILURE;
            }
            std::cout << "Smoke test completed: bullets=" << game_.bulletManager().activeCount()
                      << ", score=" << static_cast<int>(game_.score())
                      << ", path samples=" << pathTracer_.sampleCount() << ".\n";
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
    if (glutCreateWindow("Luminous Loop") <= 0) {
        std::cerr << "[OpenGL] FreeGLUT failed to create an OpenGL 4.3 window.\n";
        return false;
    }

    glewExperimental = GL_TRUE;
    const GLenum glewResult = glewInit();
    glGetError(); // GLEW probes deprecated enums in a core profile.
    if (glewResult != GLEW_OK) {
        std::cerr << "[OpenGL] GLEW initialization failed: " << glewGetErrorString(glewResult) << '\n';
        return false;
    }

    printGlString(GL_VENDOR, "GL_VENDOR");
    printGlString(GL_RENDERER, "GL_RENDERER");
    printGlString(GL_VERSION, "GL_VERSION");
    printGlString(GL_SHADING_LANGUAGE_VERSION, "GL_SHADING_LANGUAGE_VERSION");

    glutDisplayFunc(displayCallback);
    glutIdleFunc(idleCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardDownCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialDownCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutCloseFunc(closeCallback);
    glutIgnoreKeyRepeat(1);
    createMenu();
    return true;
}

bool Application::validateCapabilities() const {
    if (!GLEW_VERSION_4_3) {
        std::cerr << "[OpenGL] OpenGL 4.3 is required (compute shaders and SSBOs).\n";
        return false;
    }
    GLint imageUnits = 0, ssboBindings = 0, maxInvocations = 0;
    glGetIntegerv(GL_MAX_IMAGE_UNITS, &imageUnits);
    glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &ssboBindings);
    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &maxInvocations);
    if (imageUnits < 1 || ssboBindings < 1 || maxInvocations < 64) {
        std::cerr << "[OpenGL] Insufficient compute support: imageUnits=" << imageUnits
                  << ", ssboBindings=" << ssboBindings << ", maxInvocations=" << maxInvocations << '\n';
        return false;
    }
    return true;
}

bool Application::validateComputeBaseline() {
    if (!computeBaselineProgram_.load({{GL_COMPUTE_SHADER, shaderPath("solid.comp")}})) return false;
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32F, 16, 16);
    computeBaselineProgram_.use();
    glBindImageTexture(0, texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glDispatchCompute(2, 2, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    const GLenum error = glGetError();
    glDeleteTextures(1, &texture);
    if (error != GL_NO_ERROR) {
        std::cerr << "[OpenGL] Compute baseline failed with error 0x" << std::hex << error << std::dec << '\n';
        return false;
    }
    return true;
}

bool Application::initializeSystems() {
    return validateComputeBaseline() && rasterRenderer_.initialize() && pathTracer_.initialize();
}

void Application::createMenu() {
    glutCreateMenu(menuCallback);
    glutAddMenuEntry("Start / Resume", 1);
    glutAddMenuEntry("Restart", 2);
    glutAddMenuEntry("Pause", 3);
    glutAddMenuEntry("Photo mode (Space)", 4);
    glutAddMenuEntry("Toggle debug title", 5);
    glutAddMenuEntry("Exit", 9);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

void Application::shutdown() {
    if (!initialized_ && !glGetString(GL_VERSION)) return;
    rasterRenderer_.shutdown();
    pathTracer_.shutdown();
    computeBaselineProgram_.reset();
    initialized_ = false;
}

void Application::render() {
    if (photoMode_) pathTracer_.render(windowWidth_, windowHeight_);
    else rasterRenderer_.render(game_, windowWidth_, windowHeight_);
    glutSwapBuffers();
    ++framesSinceTitle_;
}

void Application::idle() {
    const auto now = std::chrono::steady_clock::now();
    const double frameTime = std::min(0.25, std::chrono::duration<double>(now - previousTime_).count());
    previousTime_ = now;
    accumulator_ += frameTime;
    fpsTimer_ += frameTime;

    int updates = 0;
    while (accumulator_ >= kFixedStep && updates < kMaxUpdatesPerFrame) {
        if (!photoMode_) game_.update(static_cast<float>(kFixedStep));
        accumulator_ -= kFixedStep;
        ++updates;
    }
    if (updates == kMaxUpdatesPerFrame) accumulator_ = 0.0;

    if (fpsTimer_ >= 0.25) {
        fps_ = static_cast<float>(framesSinceTitle_ / fpsTimer_);
        framesSinceTitle_ = 0;
        fpsTimer_ = 0.0;
        updateWindowTitle();
    }
    glutPostRedisplay();
}

void Application::resize(int width, int height) {
    windowWidth_ = std::max(width, 1);
    windowHeight_ = std::max(height, 1);
}

void Application::keyboard(unsigned char key, bool pressed) {
    if (photoMode_ && pressed && pathTracer_.moveCamera(key)) return;
    game_.setKey(key, pressed);
    game_.setPrecisionMode((glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0);
    if (!pressed) return;
    if (key == 27) game_.togglePause();
    if (key == ' ') togglePhotoMode();
    if ((key == 'r' || key == 'R') && game_.state() == Game::State::GameOver) game_.restart();
}

void Application::specialKey(int key, bool pressed) {
    game_.setSpecialKey(key, pressed);
    game_.setPrecisionMode((glutGetModifiers() & GLUT_ACTIVE_SHIFT) != 0);
}

void Application::menu(int command) {
    switch (command) {
    case 1: game_.setPaused(false); break;
    case 2: game_.restart(); break;
    case 3: game_.setPaused(true); break;
    case 4: togglePhotoMode(); break;
    case 5: debugEnabled_ = !debugEnabled_; updateWindowTitle(); break;
    case 9: glutLeaveMainLoop(); break;
    default: break;
    }
}

void Application::togglePhotoMode() {
    if (!photoMode_) {
        resumeAfterPhoto_ = game_.state() == Game::State::Playing;
        game_.setPaused(true);
        pathTracer_.captureScene(game_);
        photoMode_ = true;
        std::cout << "[Photo] Entered path-traced photo mode. Camera: I/J/K/L/U/O, C resets.\n";
    } else {
        photoMode_ = false;
        if (resumeAfterPhoto_) game_.setPaused(false);
        std::cout << "[Photo] Returned to rasterized game mode.\n";
    }
    accumulator_ = 0.0;
}

void Application::updateWindowTitle() {
    if (!debugEnabled_) {
        glutSetWindowTitle("Luminous Loop");
        return;
    }
    std::ostringstream title;
    title << "Luminous Loop | " << (photoMode_ ? "PHOTO / PATH TRACE" : stateName(game_.state()))
          << " | HP " << game_.player().hp << "/3"
          << " | Score " << static_cast<int>(game_.score())
          << " | Loop " << game_.loopCount()
          << " | Speed x" << std::fixed << std::setprecision(2) << game_.bulletSpeedMultiplier()
          << " | Bullets " << game_.bulletManager().activeCount()
          << " (enhanced " << game_.bulletManager().enhancedCount() << ")"
          << (photoMode_ ? (" | Samples " + std::to_string(pathTracer_.sampleCount())) : "")
          << " | " << static_cast<int>(fps_) << " FPS";
    glutSetWindowTitle(title.str().c_str());
}

void Application::displayCallback() { instance().render(); }
void Application::idleCallback() { instance().idle(); }
void Application::reshapeCallback(int width, int height) { instance().resize(width, height); }
void Application::keyboardDownCallback(unsigned char key, int, int) { instance().keyboard(key, true); }
void Application::keyboardUpCallback(unsigned char key, int, int) { instance().keyboard(key, false); }
void Application::specialDownCallback(int key, int, int) { instance().specialKey(key, true); }
void Application::specialUpCallback(int key, int, int) { instance().specialKey(key, false); }
void Application::menuCallback(int command) { instance().menu(command); }
void Application::closeCallback() { instance().initialized_ = false; }
