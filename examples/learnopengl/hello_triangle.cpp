#include "shader_program.h"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

constexpr GLfloat vertices[] = {
    -0.5f, -0.5f, 0.0f,
     0.5f, -0.5f, 0.0f,
     0.0f,  0.5f, 0.0f,
};

constexpr char vertexShaderSource[] = R"(#version 330 core
layout (location = 0) in vec3 aPos;
uniform float scaleX;

void main()
{
    gl_Position = vec4(aPos.x * scaleX, aPos.yz, 1.0);
}
)";

constexpr char fragmentShaderSource[] = R"(#version 330 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)";

void reportGlfwError(int code, const char* description)
{
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

void framebufferSizeChanged(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

GLuint createProgram()
{
    const GLuint vertexShader = learnopengl::compileShader(GL_VERTEX_SHADER, vertexShaderSource, "Vertex");
    if (!vertexShader) {
        return 0;
    }
    const GLuint fragmentShader = learnopengl::compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource, "Fragment");
    if (!fragmentShader) {
        glDeleteShader(vertexShader);
        return 0;
    }

    const GLuint program = learnopengl::linkProgram(vertexShader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

struct TriangleState {
    bool mirrored = false;
    bool cullBackFaces = false;
};

void updateTitle(GLFWwindow* window, const TriangleState& state)
{
    char title[128];
    std::snprintf(title, sizeof(title), "Hello Triangle | M: mirror %s | C: back-face culling %s",
                  state.mirrored ? "ON" : "OFF", state.cullBackFaces ? "ON" : "OFF");
    glfwSetWindowTitle(window, title);
}

void keyPressed(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS) return;
    auto& state = *static_cast<TriangleState*>(glfwGetWindowUserPointer(window));
    switch (key) {
    case GLFW_KEY_M: state.mirrored = !state.mirrored; break;
    case GLFW_KEY_C: state.cullBackFaces = !state.cullBackFaces; break;
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); return;
    default: return;
    }
    updateTitle(window, state);
}

void drawFrame(GLuint program, GLuint vao, GLint scaleLocation, const TriangleState& state)
{
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(program);
    glUniform1f(scaleLocation, state.mirrored ? -1.0f : 1.0f);
    if (state.cullBackFaces) {
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

bool pixelMatches(int x, int y, int red, int green, int blue)
{
    GLubyte pixel[4] = {};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    return std::abs(pixel[0] - red) <= 2 &&
           std::abs(pixel[1] - green) <= 2 &&
           std::abs(pixel[2] - blue) <= 2;
}

int checkFrame(int width, int height, const TriangleState& state)
{
    const bool culled = state.mirrored && state.cullBackFaces;
    const bool centerMatches = culled ? pixelMatches(width / 2, height / 2, 51, 77, 77)
                                     : pixelMatches(width / 2, height / 2, 255, 128, 51);
    const bool backgroundMatches = pixelMatches(width / 8, height / 8, 51, 77, 77);
    const GLenum error = glGetError();
    if (!centerMatches || !backgroundMatches || error != GL_NO_ERROR) {
        std::fprintf(stderr, "Triangle check failed (mirror=%d, cull=%d, center=%d, background=%d, GL error 0x%04x).\n",
                     state.mirrored, state.cullBackFaces, centerMatches, backgroundMatches, error);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int runTriangle(GLFWwindow* window, bool checkOnly)
{
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) ||
        !GLAD_GL_VERSION_3_3) {
        std::fputs("GLAD could not load OpenGL 3.3.\n", stderr);
        return EXIT_FAILURE;
    }

    const GLuint program = createProgram();
    if (!program) {
        return EXIT_FAILURE;
    }

    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(0);

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    framebufferSizeChanged(window, width, height);

    int status = EXIT_SUCCESS;
    TriangleState state;
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    const GLint scaleLocation = glGetUniformLocation(program, "scaleX");
    if (checkOnly) {
        for (int mode = 0; mode < 4; ++mode) {
            state.mirrored = (mode & 1) != 0;
            state.cullBackFaces = (mode & 2) != 0;
            drawFrame(program, vao, scaleLocation, state);
            status = checkFrame(width, height, state);
            if (status != EXIT_SUCCESS) break;
        }
        if (status == EXIT_SUCCESS) {
            std::puts("Triangle and background pixel checks passed for all four mirror/culling combinations.");
        }
    } else {
        updateTitle(window, state);
        glfwSetWindowUserPointer(window, &state);
        glfwSetKeyCallback(window, keyPressed);
        glfwSetFramebufferSizeCallback(window, framebufferSizeChanged);
        glfwSwapInterval(1);
        while (!glfwWindowShouldClose(window)) {
            drawFrame(program, vao, scaleLocation, state);
            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    return status;
}

} // namespace

int main(int argc, char* argv[])
{
    const bool checkOnly = argc == 2 && std::strcmp(argv[1], "--check") == 0;
    if (argc != 1 && !checkOnly) {
        std::fprintf(stderr, "Usage: %s [--check]\n", argv[0]);
        return EXIT_FAILURE;
    }

    glfwSetErrorCallback(reportGlfwError);
    if (!glfwInit()) {
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    if (checkOnly) {
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    }

    GLFWwindow* window = glfwCreateWindow(800, 600, "LearnOpenGL - Hello Triangle", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const int status = runTriangle(window, checkOnly);
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
