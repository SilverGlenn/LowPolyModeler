#include "camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

OrbitCamera::OrbitCamera(float fov, float nearPlane, float farPlane)
    : m_fov(fov), m_near(nearPlane), m_far(farPlane) {
    theta = targetTheta;
    phi = targetPhi;
    distance = targetDistance;
}

void OrbitCamera::orbit(float dx, float dy) {
    targetTheta -= dx * 0.3f;
    targetPhi += dy * 0.3f;
    targetPhi = std::clamp(targetPhi, 1.0f, MAX_PHI);
}

void OrbitCamera::pan(float dx, float dy) {
    glm::vec3 right = glm::cross(position() - target, glm::vec3(0, 1, 0));
    right = glm::normalize(right);
    glm::vec3 up = glm::cross(right, position() - target);
    up = glm::normalize(up);

    float panSpeed = distance * 0.002f;
    target += -right * dx * panSpeed + up * dy * panSpeed;
}

void OrbitCamera::zoom(float delta) {
    targetDistance -= delta * 0.5f;
    targetDistance = std::clamp(targetDistance, MIN_DIST, MAX_DIST);
}

void OrbitCamera::setTarget(const glm::vec3& t) {
    target = t;
}

void OrbitCamera::animateToTarget(const glm::vec3& newTarget, float newDist, float duration) {
    animStartTarget = target;
    animStartDist = distance;
    animEndTarget = newTarget;
    animEndDist = newDist;
    animTime = 0.0f;
    animDuration = duration;
    animating = true;
}

void OrbitCamera::update(float dt) {
    if (animating) {
        animTime += dt;
        float t = std::clamp(animTime / animDuration, 0.0f, 1.0f);
        // Ease-out cubic: 1 - (1-t)^3
        float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        target = animStartTarget + (animEndTarget - animStartTarget) * ease;
        targetDistance = animStartDist + (animEndDist - animStartDist) * ease;
        targetPhi = phi;
        targetTheta = theta;
        if (t >= 1.0f) {
            animating = false;
            target = animEndTarget;
            targetDistance = animEndDist;
        }
    }

    theta += (targetTheta - theta) * DAMPING;
    phi += (targetPhi - phi) * DAMPING;
    distance += (targetDistance - distance) * DAMPING;
}

void OrbitCamera::setViewport(int width, int height) {
    m_width = width;
    m_height = height;
}

glm::mat4 OrbitCamera::viewMatrix() const {
    float radTheta = glm::radians(theta);
    float radPhi = glm::radians(phi);

    glm::vec3 eye;
    eye.x = target.x + distance * cos(radPhi) * sin(radTheta);
    eye.y = target.y + distance * sin(radPhi);
    eye.z = target.z + distance * cos(radPhi) * cos(radTheta);

    return glm::lookAt(eye, target, glm::vec3(0, 1, 0));
}

glm::mat4 OrbitCamera::projectionMatrix() const {
    float aspect = m_width > 0 ? float(m_width) / float(m_height) : 1.0f;
    return glm::perspective(glm::radians(m_fov), aspect, m_near, m_far);
}

glm::vec3 OrbitCamera::position() const {
    float radTheta = glm::radians(theta);
    float radPhi = glm::radians(phi);
    return glm::vec3(
        target.x + distance * cos(radPhi) * sin(radTheta),
        target.y + distance * sin(radPhi),
        target.z + distance * cos(radPhi) * cos(radTheta)
    );
}
