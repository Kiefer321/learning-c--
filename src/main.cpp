#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <unordered_map>
#include <set>
#include "Mesh.h"
#include "Camera.h"

// Input actions
enum Action {
    MOVE_FORWARD,
    MOVE_BACKWARD,
    MOVE_LEFT,
    MOVE_RIGHT,
    MOVE_UP,
    MOVE_DOWN,
    TOGGLE_MOUSE,
    TOGGLE_FULLSCREEN
};

// whats difference between enum and enum class in c++?
// - enum: not strongly typed, can be implicitly converted to int, and can clash with other enums
// - enum class: strongly typed, requires explicit conversion to int, and is scoped

// Input Manager
class InputManager {
public:
    std::unordered_map<int, Action> keyMappings;
    std::set<Action> activeActions;
    std::unordered_map<int, bool> previousKeyStates;
    float mouseDeltaX = 0.0f;
    float mouseDeltaY = 0.0f;

    InputManager() {
        // Default key mappings
        keyMappings[GLFW_KEY_W] = MOVE_FORWARD;
        keyMappings[GLFW_KEY_S] = MOVE_BACKWARD;
        keyMappings[GLFW_KEY_A] = MOVE_LEFT;
        keyMappings[GLFW_KEY_D] = MOVE_RIGHT;
        keyMappings[GLFW_KEY_Q] = MOVE_UP;
        keyMappings[GLFW_KEY_E] = MOVE_DOWN;
        keyMappings[GLFW_KEY_TAB] = TOGGLE_MOUSE;
        keyMappings[GLFW_KEY_F11] = TOGGLE_FULLSCREEN;
    }

    void update(GLFWwindow* window) {
        activeActions.clear();

        for (auto& pair : keyMappings) {
            int key = pair.first;
            Action action = pair.second;
            
            bool currentPressed = glfwGetKey(window, key) == GLFW_PRESS;
            bool previouslyPressed = previousKeyStates[key];

            if (action == TOGGLE_MOUSE || action == TOGGLE_FULLSCREEN) {
                // Handle as press events
                if (currentPressed && !previouslyPressed) {
                    activeActions.insert(action);
                }
            } else {
                // Handle as hold events
                if (currentPressed) {
                    activeActions.insert(action);
                }
            }

            previousKeyStates[key] = currentPressed;
        }
    }

    bool isActionActive(Action action) {
        return activeActions.count(action) > 0;
    }

    void addMouseDelta(float dx, float dy) {
        mouseDeltaX += dx;
        mouseDeltaY += dy;
    }

    void resetMouseDelta() {
        mouseDeltaX = 0.0f;
        mouseDeltaY = 0.0f;
    }
};

// Global input manager
InputManager inputManager;

// Window dimensions
int windowWidth = 800;
int windowHeight = 600;

// Fullscreen variables
bool isFullscreen = false;
int windowedX, windowedY, windowedWidth, windowedHeight;

// Timing variables
double lastTime = 0.0;

// Framebuffer size callback
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    windowWidth = width;
    windowHeight = height;
}

// Mouse variables
float lastX = windowWidth / 2.0f, lastY = windowHeight / 2.0f;
bool firstMouse = true;
float sensitivity = 0.05f;
float yaw = 0.0f, pitch = 0.0f;
float cameraSpeed = 5.0f;
bool isMouseLocked = true;

// Key press tracking (handled by InputManager)

// Mouse callback
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = ypos - lastY;

    lastX = xpos;
    lastY = ypos;

    // Add to input manager
    if (isMouseLocked) {
        inputManager.addMouseDelta(xoffset, yoffset);
    }
}

// Vertex Shader source
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
uniform mat4 mvp;
uniform mat4 model;
out vec3 Normal;
out vec3 FragPos;
void main() {
    gl_Position = mvp * vec4(aPos, 1.0);
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
}
)";

// Fragment Shader source
const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec3 Normal;
in vec3 FragPos;
uniform vec3 lightDir;
uniform vec3 objectColor;
uniform vec3 lightColor;
void main() {
    // Ambient
    float ambientStrength = 0.5;
    vec3 ambient = ambientStrength * lightColor;
    
    // Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDirection = normalize(lightDir);
    float diff = max(dot(norm, lightDirection), 0.0);
    vec3 diffuse = diff * lightColor;
    
    vec3 result = (ambient + diffuse) * objectColor;
    FragColor = vec4(result, 1.0);
}
)";

int main() {
    std::cout << "Starting OpenGL application..." << std::endl;

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Enable 4x multisample anti-aliasing
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Meu Projeto OpenGL", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    // Set framebuffer size callback for window resizing
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Enable V-sync to prevent screen tearing
    glfwSwapInterval(1);

    // Set up mouse input
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }

    glfwSetCursorPosCallback(window, mouse_callback);

    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Build and compile shader program
    int success;
    char infoLog[512];

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int mvpLoc = glGetUniformLocation(shaderProgram, "mvp");
    int modelLoc = glGetUniformLocation(shaderProgram, "model");
    int lightDirLoc = glGetUniformLocation(shaderProgram, "lightDir");
    int objectColorLoc = glGetUniformLocation(shaderProgram, "objectColor");
    int lightColorLoc = glGetUniformLocation(shaderProgram, "lightColor");

    // Create camera
    Camera camera(70.0f, (float)windowWidth / windowHeight);

    glm::vec3 cubePosition(0.0f, 0.0f, 0.0f);

    // Initialize timing
    lastTime = glfwGetTime();

    // Create meshes
    Mesh cube1;
    // Front face (z = -0.5)
    cube1.vertices = {
        {-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f}, // 0
        { 0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f}, // 1
        { 0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f}, // 2
        {-0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f}, // 3
        // Back face (z = 0.5)
        {-0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f}, // 4
        { 0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f}, // 5
        { 0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f}, // 6
        {-0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f}, // 7
        // Left face (x = -0.5)
        {-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f}, // 8
        {-0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f}, // 9
        {-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f}, // 10
        {-0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f}, // 11
        // Right face (x = 0.5)
        { 0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f}, // 12
        { 0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f}, // 13
        { 0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f}, // 14
        { 0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f}, // 15
        // Top face (y = 0.5)
        {-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f}, // 16
        { 0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f}, // 17
        { 0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f}, // 18
        {-0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f}, // 19
        // Bottom face (y = -0.5)
        {-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f}, // 20
        { 0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f}, // 21
        { 0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f}, // 22
        {-0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f}  // 23
    };
    cube1.indices = {
        0,1,2, 2,3,0,       // front
        4,5,6, 6,7,4,       // back
        8,9,10, 10,11,8,    // left
        12,13,14, 14,15,12, // right
        16,17,18, 18,19,16, // top
        20,21,22, 22,23,20  // bottom
    };

    // Create batch renderer
    BatchRenderer batch;
    batch.addMesh(&cube1);
    batch.buildBatch();

    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        // Update input manager
        inputManager.update(window);

        // Handle mouse rotation
        yaw -= inputManager.mouseDeltaX * sensitivity;
        pitch -= inputManager.mouseDeltaY * sensitivity;
        inputManager.resetMouseDelta();

        // Clamp pitch
        if (pitch > 89) pitch = 89;
        if (pitch < -89) pitch = -89;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // Handle input actions
        if (inputManager.isActionActive(TOGGLE_MOUSE)) {
            isMouseLocked = !isMouseLocked;
            if (isMouseLocked) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                glfwSetCursorPos(window, windowWidth / 2.0, windowHeight / 2.0);
                firstMouse = true; // Reset mouse state
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
        }

        if (inputManager.isActionActive(TOGGLE_FULLSCREEN)) {
            if (!isFullscreen) {
                // Store windowed position and size
                glfwGetWindowPos(window, &windowedX, &windowedY);
                glfwGetWindowSize(window, &windowedWidth, &windowedHeight);
                
                // Get primary monitor
                GLFWmonitor* monitor = glfwGetPrimaryMonitor();
                const GLFWvidmode* mode = glfwGetVideoMode(monitor);
                
                // Go fullscreen
                glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
                isFullscreen = true;
            } else {
                // Go windowed
                glfwSetWindowMonitor(window, NULL, windowedX, windowedY, windowedWidth, windowedHeight, 0);
                isFullscreen = false;
            }
        }

        // 1. Create separate quaternions for each axis
        glm::quat qPitch = glm::angleAxis(glm::radians(pitch), glm::vec3(1, 0, 0));
        glm::quat qYaw   = glm::angleAxis(glm::radians(yaw),   glm::vec3(0, 1, 0));

        // 2. Combine them (Order matters! Yaw first, then Pitch)
        camera.orientation = qYaw * qPitch;

        glm::mat4 model = glm::translate(glm::mat4(1.0f), cubePosition);

        // Update camera aspect ratio
        camera.aspect = (float)windowWidth / windowHeight;

        glm::mat4 mvp = camera.getProjectionMatrix() * camera.getViewMatrix() * model;

        // Camera movement
        if (inputManager.isActionActive(MOVE_FORWARD)) {
            camera.position += camera.forwardVec * cameraSpeed * (float)deltaTime;
        }
        if (inputManager.isActionActive(MOVE_BACKWARD)) {
            camera.position -= camera.forwardVec * cameraSpeed * (float)deltaTime;
        }
        if (inputManager.isActionActive(MOVE_LEFT)) {
            camera.position -= camera.rightVec * cameraSpeed * (float)deltaTime;
        }
        if (inputManager.isActionActive(MOVE_RIGHT)) {
            camera.position += camera.rightVec * cameraSpeed * (float)deltaTime;
        }
        if (inputManager.isActionActive(MOVE_UP)) {
            camera.position += camera.upVec * cameraSpeed * (float)deltaTime;
        }
        if (inputManager.isActionActive(MOVE_DOWN)) {
            camera.position -= camera.upVec * cameraSpeed * (float)deltaTime;
        }

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            cubePosition.y += 0.001f * (float)deltaTime;
        }

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
        glUniform3f(lightDirLoc, 1.0f, 1.0f, 1.0f); // Light direction from light to surface
        glUniform3f(objectColorLoc, 1.0f, 0.5f, 0.2f); // Orange color
        glUniform3f(lightColorLoc, 1.0f, 1.0f, 1.0f);   // White light

        batch.updateDirtyMeshes(); // Update only changed parts
        batch.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}