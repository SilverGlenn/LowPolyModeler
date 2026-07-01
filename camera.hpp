#pragma once

#include <glm/glm.hpp>

class OrbitCamera {
public:
    OrbitCamera(float fov = 50.0f, float nearPlane = 0.1f, float farPlane = 100.0f);

    void orbit(float dx, float dy);
    void pan(float dx, float dy);
    void zoom(float delta);

    void setTarget(const glm::vec3& target);
    void animateToTarget(const glm::vec3& target, float distance = 4.0f, float duration = 0.6f);

    void update(float dt);
    void setViewport(int width, int height);

    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix() const;
    glm::vec3 position() const;
    glm::vec3 getTarget() const { return target; }

    int viewportWidth() const { return m_width; }
    int viewportHeight() const { return m_height; }
    float fov() const { return m_fov; }

private:
    // Target values (set by input)
    float targetTheta = 0.0f;
    float targetPhi = 45.0f;
    float targetDistance = 8.0f;
    glm::vec3 target{0.0f, 0.5f, 0.0f};

    // Current smoothed values
    float theta = 0.0f;
    float phi = 45.0f;
    float distance = 8.0f;

    // Animation
    bool animating = false;
    float animTime = 0.0f;
    float animDuration = 0.0f;
    glm::vec3 animStartTarget{0.0f};
    float animStartDist = 0.0f;
    glm::vec3 animEndTarget{0.0f};
    float animEndDist = 0.0f;

    float m_fov;
    float m_near;
    float m_far;
    int m_width = 1280;
    int m_height = 720;

    static constexpr float DAMPING = 0.12f;
    static constexpr float MIN_DIST = 1.5f;
    static constexpr float MAX_DIST = 40.0f;
    static constexpr float MAX_PHI = 85.0f;
};
