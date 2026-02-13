#pragma once
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

class Camera {
public:
    glm::vec3 position;
    glm::quat orientation;

    glm::vec3 rightVec;
    glm::vec3 upVec;
    glm::vec3 forwardVec;

    float fov, aspect, nearPlane, farPlane;

    Camera(float fov = 45.0f, float aspect = 800.0f/600.0f, float near = 0.1f, float far = 100.0f);
    void update(float deltaTime);
    glm::mat4 getViewMatrix();
    glm::mat4 getProjectionMatrix() const;
};