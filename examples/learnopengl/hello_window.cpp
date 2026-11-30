#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

void reportGlfwError(int code, const char* description)
{
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

void framebufferSizeChanged(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

void clearFrame()
{
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

int checkContext()
{
    GLint major = 0;
    GLint minor = 0;
    GLint profile = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));

    clearFrame();
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::fprintf(stderr, "OpenGL context check or clear failed (GL error 0x%04x).\n", error);
        return EXIT_FAILURE;
    }
    if (!version || major < 3 || (major == 3 && minor < 3) ||
        !(profile & GL_CONTEXT_CORE_PROFILE_BIT)) {
        std::fprintf(stderr, "Expected OpenGL 3.3 Core or newer, got %d.%d (profile mask 0x%x).\n",
                     major, minor, static_cast<unsigned>(profile));
        return EXIT_FAILURE;
    }

    std::printf("OpenGL %s (Core Profile). GLAD loaded OpenGL 3.3. Clear succeeded.\n", version);
    return EXIT_SUCCESS;
}

int runWindow(GLFWwindow* window, bool checkOnly)
{
    glfwMakeContextCurrent(window);
    if (glfwGetCurrentContext() != window) {
        std::fputs("Could not make the OpenGL context current.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fputs("GLAD could not load OpenGL.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!GLAD_GL_VERSION_3_3) {
        std::fputs("GLAD requires OpenGL 3.3 or newer for this example.\n", stderr);
        return EXIT_FAILURE;
    }

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    framebufferSizeChanged(window, width, height);

    if (checkOnly) {
        return checkContext();
    }

    glfwSetFramebufferSizeCallback(window, framebufferSizeChanged);
    glfwSwapInterval(1);
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        clearFrame();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    return EXIT_SUCCESS;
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "LearnOpenGL", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const int status = runWindow(window, checkOnly);
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
