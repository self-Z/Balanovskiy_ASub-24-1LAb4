#define GLEW_DLL
#define GLFW_DLL
#include <iostream>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include "GL/glew.h"
#include "GLFW/glfw3.h"
#include "glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

// ---------- ТРЕУГОЛЬНИК ----------
float vertex[] = {
    -0.5f, -0.5f, 0.0f,
     0.5f, -0.5f, 0.0f,
     0.0f,  0.5f, 0.0f
};

// ---------- Камера ----------
glm::vec3 cameraPosition = glm::vec3(0.0, 0.0, 3.0);
glm::vec3 cameraFront = glm::vec3(0.0, 0.0, -1.0);
glm::vec3 cameraUp = glm::vec3(0.0, 1.0, 0.0);

// ---------- Прототипы ----------
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
std::string readShaderFile(const char* filename);

// ---------- Глобальные переменные ввода ----------
const unsigned int SCR_WIDTH = 1024;
const unsigned int SCR_HEIGHT = 768;
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMous = true;
float yaw = -90.0f;
float pich = 0.0f;
float fov = 45.0f;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

int main() {
    // --- GLFW ---
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(512, 512, "Triangle", NULL, NULL);
    if (!window) { glfwTerminate(); return -2; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // --- GLEW ---
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -3;
    glViewport(0, 0, 512, 512);

    // --- VAO / VBO ---
    GLuint vbo, vao;
    glGenBuffers(1, &vbo);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex), vertex, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- Шейдеры из файлов ---
    std::string vertCode = readShaderFile("vertex.glsl");
    std::string fragCode = readShaderFile("fragment.glsl");
    if (vertCode.empty() || fragCode.empty()) return -4;
    const char* vert_shader = vertCode.c_str();
    const char* frag_shader = fragCode.c_str();

    GLuint vertS = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragS = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vertS, 1, &vert_shader, NULL);
    glShaderSource(fragS, 1, &frag_shader, NULL);
    glCompileShader(vertS);
    glCompileShader(fragS);

    GLint success;
    GLchar infoLog[512];
    glGetShaderiv(vertS, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(vertS, 512, NULL, infoLog); std::cerr << infoLog << std::endl; }
    glGetShaderiv(fragS, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(fragS, 512, NULL, infoLog); std::cerr << infoLog << std::endl; }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertS);
    glAttachShader(program, fragS);
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) { glGetProgramInfoLog(program, 512, NULL, infoLog); std::cerr << infoLog << std::endl; }
    glDeleteShader(vertS);
    glDeleteShader(fragS);

    GLint timeLoc = glGetUniformLocation(program, "time");
    GLint transformLoc = glGetUniformLocation(program, "transform");

    // --- Главный цикл ---
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(program);
        glUniform1f(timeLoc, currentFrame);

        glm::mat4 projection = glm::perspective(glm::radians(fov), 1.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPosition, cameraPosition + cameraFront, cameraUp);
        glm::mat4 transform = projection * view;
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transform));

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);   // <-- ТРЕУГОЛЬНИК

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    glfwTerminate();
    return 0;
}

// --- Реализации функций ---
std::string readShaderFile(const char* filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMous) { lastX = xpos; lastY = ypos; firstMous = false; }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;
    const float sensitivity = 0.1f;
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pich += yoffset;
    if (pich > 89.0f) pich = 89.0f;
    if (pich < -89.0f) pich = -89.0f;
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pich));
    front.y = sin(glm::radians(pich));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pich));
    cameraFront = glm::normalize(front);
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset;
    if (fov < 1.0f) fov = 1.0f;
    if (fov > 45.0f) fov = 45.0f;
}
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    float speed = 2.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPosition += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPosition -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPosition -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPosition += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
}