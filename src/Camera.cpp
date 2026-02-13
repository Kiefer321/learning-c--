#include "Camera.h"

Camera::Camera(float fov, float aspect, float near, float far)
    : position(0.0f, 0.0f, 3.0f), orientation(1.0f, 0.0f, 0.0f, 0.0f),
      fov(fov), aspect(aspect), nearPlane(near), farPlane(far) {}

void Camera::update(float deltaTime) {
    // Handle input here or in main
}

glm::mat4 Camera::getViewMatrix() {
    rightVec = orientation * glm::vec3(1.0f, 0.0f, 0.0f);
    upVec = orientation * glm::vec3(0.0f, 1.0f, 0.0f);
    forwardVec = orientation * glm::vec3(0.0f, 0.0f, -1.0f);

    glm::mat4 view(1.0f);
    // Rotation part (transposed)
    view[0][0] = rightVec.x; view[1][0] = rightVec.y; view[2][0] = rightVec.z;
    view[0][1] = upVec.x; view[1][1] = upVec.y; view[2][1] = upVec.z;
    view[0][2] = -forwardVec.x; view[1][2] = -forwardVec.y; view[2][2] = -forwardVec.z;

    // Translation part
    view[3][0] = -glm::dot(rightVec, position);
    view[3][1] = -glm::dot(upVec, position);
    view[3][2] = glm::dot(forwardVec, position);

    return view;
}

glm::mat4 Camera::getProjectionMatrix() const {
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}