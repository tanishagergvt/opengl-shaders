#include "camera.h"
#include <iostream>

Camera::Camera(unsigned int w, unsigned int h)
    : fovy(55), aspect(w / (float)h), nearClip(0.1), farClip(1000),
      eye(0,0,10), target(0,0,0),
      forward(0,0,-1), up(0,1,0), right(glm::cross(forward, up))
{}

void Camera::recomputeAspectRatio(unsigned int w, unsigned int h) {
    aspect = w / (float)h;
}

glm::mat4 Camera::getViewProj() {
    return getProj() * getView();
}

glm::mat4 Camera::getView() {
    return glm::lookAt(eye, target, up);
}

glm::mat4 Camera::getProj() {
    return glm::perspective(glm::radians(fovy), aspect, nearClip, farClip);
}

void Camera::RotateAboutGlobalUp(float deg) {
    // Uses radians, so convert incoming degrees first.
    const float rad = glm::radians(deg);

    // Build a rotation matrix about GLOBAL up (Y axis), not camera-local up.
    const glm::mat4 rot = glm::rotate(rad, glm::vec3(0.f, 1.f, 0.f));

    // Orbit behavior: rotate the vector from target -> eye, then reconstruct eye.
    // Using w = 0 treats this as a direction (no translation component applied).
    const glm::vec3 offset = eye - target;
    eye = target + glm::vec3(rot * glm::vec4(offset, 0.f));

    // Rotate the camera basis vectors by the same transform so orientation follows orbit.
    forward = glm::normalize(glm::vec3(rot * glm::vec4(forward, 0.f)));
    right   = glm::normalize(glm::vec3(rot * glm::vec4(right,   0.f)));
    up      = glm::normalize(glm::vec3(rot * glm::vec4(up,      0.f)));

    // Rebuild an orthonormal basis from geometry to reduce floating-point drift:
    // - forward should exactly point from eye to target
    // - right and up are recomputed via cross products to enforce perpendicularity
    forward = glm::normalize(target - eye);
    right   = glm::normalize(glm::cross(forward, up));
    up      = glm::normalize(glm::cross(right, forward));
}

void Camera::RotateAboutLocalRight(float deg) {
    // Convert to radians for GLM.
    const float rad = glm::radians(deg);

    // Rotate around the camera's current right axis (local pitch axis).
    const glm::vec3 axis = glm::normalize(right);
    const glm::mat4 rot = glm::rotate(rad, axis);

    // Orbit eye around target using that local axis.
    const glm::vec3 offset = eye - target;
    eye = target + glm::vec3(rot * glm::vec4(offset, 0.f));

    // Pitch affects forward and up. Right is re-derived below for consistency.
    forward = glm::normalize(glm::vec3(rot * glm::vec4(forward, 0.f)));
    up      = glm::normalize(glm::vec3(rot * glm::vec4(up,      0.f)));

    // Re-orthonormalize basis to keep camera frame stable over many rotations.
    forward = glm::normalize(target - eye);
    right   = glm::normalize(glm::cross(forward, up));
    up      = glm::normalize(glm::cross(right, forward));
}

void Camera::Zoom(float amt) {
    // Positive amt moves forward; negative amt moves backward.
    eye += forward * amt;
}

void Camera::PanAlongRight(float amt) {
    // Pan should translate the whole camera rig, so move both eye and target.
    const glm::vec3 d = right * amt;
    eye += d;
    target += d;
}

void Camera::PanAlongUp(float amt) {
    // Same as right-pan, but along camera-local up.
    const glm::vec3 d = up * amt;
    eye += d;
    target += d;
}
