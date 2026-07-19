#pragma once

#include "Shader.h"

#include <GL/freeglut.h>

#include <chrono>

class Application {
public:
    static Application& instance();
    int run(int argc, char** argv);

private:
    static constexpr int kRenderWidth = 640;
    static constexpr int kRenderHeight = 360;

    bool initializeOpenGL(int argc, char** argv);
    bool validateCapabilities() const;
    bool initializeComputeBaseline();
    void shutdown();
    void render();
    void resize(int width, int height);
    void keyboard(unsigned char key, int x, int y);

    static void displayCallback();
    static void reshapeCallback(int width, int height);
    static void keyboardCallback(unsigned char key, int x, int y);
    static void closeCallback();

    ShaderProgram computeProgram_;
    ShaderProgram displayProgram_;
    GLuint outputTexture_ = 0;
    GLuint fullscreenVao_ = 0;
    int windowWidth_ = 1280;
    int windowHeight_ = 720;
    bool initialized_ = false;
};
