#include "shader_program.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace {

constexpr GLfloat vertices[] = {
    -0.5f, -0.5f, -0.5f,   0.5f,  0.5f, -0.5f,   0.5f, -0.5f, -0.5f,
    -0.5f, -0.5f, -0.5f,  -0.5f,  0.5f, -0.5f,   0.5f,  0.5f, -0.5f,
    -0.5f, -0.5f,  0.5f,   0.5f, -0.5f,  0.5f,   0.5f,  0.5f,  0.5f,
    -0.5f, -0.5f,  0.5f,   0.5f,  0.5f,  0.5f,  -0.5f,  0.5f,  0.5f,
    -0.5f, -0.5f, -0.5f,  -0.5f, -0.5f,  0.5f,  -0.5f,  0.5f,  0.5f,
    -0.5f, -0.5f, -0.5f,  -0.5f,  0.5f,  0.5f,  -0.5f,  0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,   0.5f,  0.5f, -0.5f,   0.5f,  0.5f,  0.5f,
     0.5f, -0.5f, -0.5f,   0.5f,  0.5f,  0.5f,   0.5f, -0.5f,  0.5f,
    -0.5f, -0.5f, -0.5f,   0.5f, -0.5f, -0.5f,   0.5f, -0.5f,  0.5f,
    -0.5f, -0.5f, -0.5f,   0.5f, -0.5f,  0.5f,  -0.5f, -0.5f,  0.5f,
    -0.5f,  0.5f, -0.5f,  -0.5f,  0.5f,  0.5f,   0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f, -0.5f,   0.5f,  0.5f,  0.5f,   0.5f,  0.5f, -0.5f,
};
constexpr GLsizei vertexCount = sizeof(vertices) / sizeof(vertices[0]) / 3;

const glm::vec3 objectColor(1.0f, 0.5f, 0.31f);
const glm::vec3 whiteLight(1.0f);
const glm::vec3 greenLight(0.0f, 1.0f, 0.0f);
const glm::vec3 lightPosition(1.2f, 1.0f, 2.0f);
const glm::vec3 diffuseRight(1.5f, 1.2f, 1.5f);
const glm::vec3 diffuseLeft(-1.5f, 1.2f, 1.5f);
const glm::vec3 highlightLight(0.8f, 0.0f, 2.5f);

// Six consecutive vertices per face, in the order used by vertices above.
constexpr GLfloat faceNormals[][3] = {
    {0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}
};

constexpr char vertexShaderSource[] = R"(#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
out vec3 worldPos;
out vec3 worldNormal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    vec4 position = model * vec4(aPos, 1.0);
    worldPos = position.xyz;
    worldNormal = transpose(inverse(mat3(model))) * aNormal;
    gl_Position = projection * view * position;
}
)";

constexpr char objectFragmentSource[] = R"(#version 330 core
out vec4 FragColor;
uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform bool useDiffuse;
uniform bool useSpecular;
uniform vec3 cameraPos;
in vec3 worldPos;
in vec3 worldNormal;

void main()
{
    float strength = 1.0;
    float highlight = 0.0;
    if (useDiffuse) {
        vec3 N = normalize(worldNormal);
        vec3 L = normalize(lightPos - worldPos);
        strength = max(dot(N, L), 0.0);
        if (useSpecular && strength > 0.0) {
            vec3 R = reflect(-L, N);
            vec3 V = normalize(cameraPos - worldPos);
            highlight = 0.65 * pow(max(dot(R, V), 0.0), 64.0);
        }
    }
    FragColor = vec4(lightColor * (objectColor * strength + vec3(highlight)), 1.0);
}
)";

constexpr char lampFragmentSource[] = R"(#version 330 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0);
}
)";

struct Cube {
    GLuint program;
    GLuint vao;
    glm::mat4 model;
};

void reportGlfwError(int code, const char* description)
{
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

GLuint createCubeProgram(GLuint vertexShader, const char* fragmentSource, const char* name)
{
    const GLuint fragmentShader = learnopengl::compileShader(GL_FRAGMENT_SHADER, fragmentSource, name);
    if (!fragmentShader) {
        return 0;
    }

    const GLuint program = learnopengl::linkProgram(vertexShader, fragmentShader);
    glDeleteShader(fragmentShader);
    return program;
}

void drawCube(const Cube& cube, const glm::mat4& view, const glm::mat4& projection)
{
    glUniformMatrix4fv(glGetUniformLocation(cube.program, "model"), 1, GL_FALSE, glm::value_ptr(cube.model));
    glUniformMatrix4fv(glGetUniformLocation(cube.program, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(cube.program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glBindVertexArray(cube.vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

enum class LightingMode { ColorOnly, Right, Left, Camera1, Camera2 };

void selectLight(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS) return;
    auto& mode = *static_cast<LightingMode*>(glfwGetWindowUserPointer(window));
    switch (key) {
    case GLFW_KEY_RIGHT: mode = LightingMode::Right; break;
    case GLFW_KEY_LEFT: mode = LightingMode::Left; break;
    case GLFW_KEY_0: mode = LightingMode::ColorOnly; break;
    case GLFW_KEY_1: mode = LightingMode::Camera1; break;
    case GLFW_KEY_2: mode = LightingMode::Camera2; break;
    }
}

void drawFrame(int width, int height, const Cube& object, Cube lamp, const glm::vec3& lightColor,
               LightingMode mode = LightingMode::ColorOnly, bool addHighlight = false)
{
    const bool diffuse = mode != LightingMode::ColorOnly;
    glm::vec3 eye = diffuse ? glm::vec3(2.6f, 1.7f, 4.2f) : glm::vec3(1.0f, 1.7f, 4.8f);
    glm::vec3 position = diffuse ? diffuseRight : lightPosition;
    if (mode == LightingMode::Left) position = diffuseLeft;
    glm::vec3 target(0.1f, 0.0f, 0.0f);
    const bool cameraExperiment = mode == LightingMode::Camera1 || mode == LightingMode::Camera2;
    if (cameraExperiment) {
        target = glm::vec3(0.0f, 0.0f, 0.5f); // Keep the front face's center at the screen center.
        eye = mode == LightingMode::Camera1 ? glm::vec3(-1.6f, 0.0f, 4.5f) : glm::vec3(1.6f, 1.2f, 4.5f);
        position = highlightLight;
    }
    const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f));
    const float aspect = static_cast<float>(width) / height;
    const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

    glViewport(0, 0, width, height);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(object.program);
    glUniform3fv(glGetUniformLocation(object.program, "objectColor"), 1, glm::value_ptr(objectColor));
    glUniform3fv(glGetUniformLocation(object.program, "lightColor"), 1, glm::value_ptr(lightColor));
    glUniform3fv(glGetUniformLocation(object.program, "cameraPos"), 1, glm::value_ptr(eye));
    glUniform1i(glGetUniformLocation(object.program, "useSpecular"), cameraExperiment && addHighlight);
    glUniform3fv(glGetUniformLocation(object.program, "lightPos"), 1, glm::value_ptr(position));
    glUniform1i(glGetUniformLocation(object.program, "useDiffuse"), diffuse);
    drawCube(object, view, projection);

    glUseProgram(lamp.program);
    lamp.model = glm::scale(glm::translate(glm::mat4(1.0f), position), glm::vec3(0.2f));
    drawCube(lamp, view, projection);
}

bool checkPixel(const char* name, int x, int y, int red, int green, int blue)
{
    GLubyte pixel[4] = {};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    if (std::abs(pixel[0] - red) <= 2 && std::abs(pixel[1] - green) <= 2 &&
        std::abs(pixel[2] - blue) <= 2) {
        return true;
    }

    std::fprintf(stderr, "%s pixel at (%d, %d): expected (%d, %d, %d), got (%d, %d, %d).\n",
                 name, x, y, red, green, blue, pixel[0], pixel[1], pixel[2]);
    return false;
}

int checkColors(GLFWwindow* window, const Cube& object, const Cube& lamp)
{
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) {
        std::fputs("Framebuffer is empty.\n", stderr);
        return EXIT_FAILURE;
    }

    // Sample inside each cube at the default 4:3 framing.
    const int lampX = width * 73 / 100;
    const int lampY = height * 3 / 5;
    drawFrame(width, height, object, lamp, whiteLight);
    const bool coral = checkPixel("Coral cube", width / 2, height / 2, 255, 128, 79);
    const bool white = checkPixel("Lamp cube", lampX, lampY, 255, 255, 255);
    const bool background = checkPixel("Background", width / 8, height / 8, 26, 26, 26);

    drawFrame(width, height, object, lamp, greenLight);
    const bool green = checkPixel("Cube under green light", width / 2, height / 2, 0, 128, 0);
    const bool whiteUnderGreen = checkPixel("Lamp cube under green light", lampX, lampY, 255, 255, 255);
    // Aim at the interior of the +X face in the diffuse camera view.
    const int sideX = width * 58 / 100;
    const int sideY = height / 2;
    drawFrame(width, height, object, lamp, whiteLight, LightingMode::Right);
    GLubyte litSide[4] = {};
    glReadPixels(sideX, sideY, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, litSide);
    const bool sideLit = litSide[0] > 50 && litSide[0] > litSide[1] && litSide[1] > litSide[2];
    drawFrame(width, height, object, lamp, whiteLight, LightingMode::Left);
    const bool sideDark = checkPixel("Right face with light on left", sideX, sideY, 0, 0, 0);
    std::printf("Right-face sample with light on right: RGB (%u, %u, %u).\n",
                unsigned(litSide[0]), unsigned(litSide[1]), unsigned(litSide[2]));
    // Both cameras aim at (0, 0, 0.5). The diffuse cosine there is 2 / length((0.8, 0, 2)).
    bool cameraChecks = true;
    for (const auto mode : {LightingMode::Camera1, LightingMode::Camera2}) {
        drawFrame(width, height, object, lamp, whiteLight, mode);
        cameraChecks &= checkPixel("Diffuse face center", width / 2, height / 2, 237, 118, 73);
        drawFrame(width, height, object, lamp, whiteLight, mode, true);
        const bool aligned = mode == LightingMode::Camera1;
        cameraChecks &= checkPixel("Glossy face center", width / 2, height / 2,
                                   aligned ? 255 : 237, aligned ? 255 : 118, aligned ? 239 : 73);
    }
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        std::fprintf(stderr, "Colors scene check failed (GL error 0x%04x).\n", error);
    }
    if (!coral || !white || !background || !green || !whiteUnderGreen || !sideLit || !sideDark || !cameraChecks || error != GL_NO_ERROR) {
        return EXIT_FAILURE;
    }

    std::puts("Color, diffuse and two-camera specular pixel checks passed.");
    return EXIT_SUCCESS;
}

int runColors(GLFWwindow* window, bool checkOnly)
{
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) ||
        !GLAD_GL_VERSION_3_3) {
        std::fputs("GLAD could not load OpenGL 3.3.\n", stderr);
        return EXIT_FAILURE;
    }

    const GLuint vertexShader = learnopengl::compileShader(GL_VERTEX_SHADER, vertexShaderSource, "Vertex");
    if (!vertexShader) {
        return EXIT_FAILURE;
    }

    const GLuint objectProgram = createCubeProgram(vertexShader, objectFragmentSource, "Object fragment");
    const GLuint lampProgram = createCubeProgram(vertexShader, lampFragmentSource, "Lamp fragment");
    glDeleteShader(vertexShader);
    if (!objectProgram || !lampProgram) {
        glDeleteProgram(objectProgram);
        glDeleteProgram(lampProgram);
        return EXIT_FAILURE;
    }

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Each cube has its own vertex layout, with both describing positions in the same VBO.
    GLuint vaos[2] = {};
    glGenVertexArrays(2, vaos);
    for (const GLuint vao : vaos) {
        glBindVertexArray(vao);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(0);
    }

    GLfloat normals[vertexCount][3];
    for (int i = 0; i < vertexCount; ++i) {
        std::memcpy(normals[i], faceNormals[i / 6], sizeof(normals[i]));
    }
    GLuint normalBuffer = 0;
    glGenBuffers(1, &normalBuffer);
    glBindVertexArray(vaos[0]);
    glBindBuffer(GL_ARRAY_BUFFER, normalBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normals), normals, GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(1);

    const glm::mat4 identity(1.0f);
    const Cube object{objectProgram, vaos[0], identity};
    const Cube lamp{lampProgram, vaos[1], identity};
    glEnable(GL_DEPTH_TEST);

    int status = EXIT_SUCCESS;
    if (checkOnly) {
        status = checkColors(window, object, lamp);
    } else {
        LightingMode mode = LightingMode::ColorOnly;
        glfwSetWindowUserPointer(window, &mode);
        glfwSetKeyCallback(window, selectLight);
        glfwSetWindowTitle(window, "Lighting | 1/2: cameras, hold S: specular | Left/Right: move light | 0: colors | G: green");
        glfwSwapInterval(1);
        while (!glfwWindowShouldClose(window)) {
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            if (width > 0 && height > 0) {
                const bool green = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
                const bool addHighlight = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
                drawFrame(width, height, object, lamp, green ? greenLight : whiteLight, mode, addHighlight);
                glfwSwapBuffers(window);
            }
            glfwPollEvents();
        }
    }

    glDeleteVertexArrays(2, vaos);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &normalBuffer);
    glDeleteProgram(objectProgram);
    glDeleteProgram(lampProgram);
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "LearnOpenGL - Lighting: Colors", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }

    const int status = runColors(window, checkOnly);
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
