#pragma once

#include "Game.h"
#include "PathTracer.h"
#include "RasterRenderer.h"
#include "Shader.h"

#include <GL/freeglut.h>

#include <chrono>

class Application {
public:
    static Application& instance();
    int run(int argc, char** argv);

private:
    bool initializeOpenGL(int argc, char** argv);
    bool validateCapabilities() const;
    bool validateComputeBaseline();
    bool initializeSystems();
    void createMenu();
    void shutdown();
    void render();
    void idle();
    void resize(int width, int height);
    void keyboard(unsigned char key, bool pressed);
    void specialKey(int key, bool pressed);
    void menu(int command);
    void togglePhotoMode();
    void saveScreenshot();
    void updateWindowTitle();

    static void displayCallback();
    static void idleCallback();
    static void reshapeCallback(int width, int height);
    static void keyboardDownCallback(unsigned char key, int x, int y);
    static void keyboardUpCallback(unsigned char key, int x, int y);
    static void specialDownCallback(int key, int x, int y);
    static void specialUpCallback(int key, int x, int y);
    static void menuCallback(int command);
    static void closeCallback();

    Game game_;
    RasterRenderer rasterRenderer_;
    PathTracer pathTracer_;
    ShaderProgram computeBaselineProgram_;
    int windowWidth_ = 1280;
    int windowHeight_ = 720;
    bool initialized_ = false;
    bool debugEnabled_ = true;
    bool photoMode_ = false;
    bool resumeAfterPhoto_ = true;
    bool screenshotRequested_ = false;
    unsigned int screenshotCounter_ = 0;
    double accumulator_ = 0.0;
    double fpsTimer_ = 0.0;
    int framesSinceTitle_ = 0;
    float fps_ = 0.0f;
    std::chrono::steady_clock::time_point previousTime_{};
};
