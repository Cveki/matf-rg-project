// clang-format off
#include <glad/glad.h>
// clang-format on
#include <engine/graphics/OpenGL.hpp>
#include <engine/graphics/PointShadow.hpp>
#include <engine/resources/Shader.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>

namespace engine::graphics {

void PointShadow::initialize(int resolution) {
    m_resolution = resolution;

    CHECKED_GL_CALL(glGenTextures, 1, &m_depth_cubemap);
    CHECKED_GL_CALL(glBindTexture, GL_TEXTURE_CUBE_MAP, m_depth_cubemap);
    for (int i = 0; i < 6; ++i) {
        CHECKED_GL_CALL(glTexImage2D, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT, resolution,
                        resolution, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }
    CHECKED_GL_CALL(glTexParameteri, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    CHECKED_GL_CALL(glTexParameteri, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    CHECKED_GL_CALL(glTexParameteri, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    CHECKED_GL_CALL(glTexParameteri, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    CHECKED_GL_CALL(glTexParameteri, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    CHECKED_GL_CALL(glGenFramebuffers, 1, &m_fbo);
    CHECKED_GL_CALL(glBindFramebuffer, GL_FRAMEBUFFER, m_fbo);
    CHECKED_GL_CALL(glFramebufferTexture, GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, m_depth_cubemap, 0);
    CHECKED_GL_CALL(glDrawBuffer, GL_NONE);
    CHECKED_GL_CALL(glReadBuffer, GL_NONE);
    CHECKED_GL_CALL(glBindFramebuffer, GL_FRAMEBUFFER, 0);
}

void PointShadow::begin_capture(const glm::vec3 &light_position, float far_plane,
                                const resources::Shader *depth_shader) {
    glm::mat4 shadow_proj = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, far_plane);
    glm::mat4 shadow_transforms[6] = {
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(1.0f, 0.0f, 0.0f),
                                      glm::vec3(0.0f, -1.0f, 0.0f)),
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(-1.0f, 0.0f, 0.0f),
                                      glm::vec3(0.0f, -1.0f, 0.0f)),
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(0.0f, 1.0f, 0.0f),
                                      glm::vec3(0.0f, 0.0f, 1.0f)),
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(0.0f, -1.0f, 0.0f),
                                      glm::vec3(0.0f, 0.0f, -1.0f)),
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(0.0f, 0.0f, 1.0f),
                                      glm::vec3(0.0f, -1.0f, 0.0f)),
            shadow_proj * glm::lookAt(light_position, light_position + glm::vec3(0.0f, 0.0f, -1.0f),
                                      glm::vec3(0.0f, -1.0f, 0.0f))};

    CHECKED_GL_CALL(glViewport, 0, 0, m_resolution, m_resolution);
    CHECKED_GL_CALL(glBindFramebuffer, GL_FRAMEBUFFER, m_fbo);
    CHECKED_GL_CALL(glClear, GL_DEPTH_BUFFER_BIT);

    depth_shader->use();
    for (int i = 0; i < 6; ++i) {
        depth_shader->set_mat4("shadowMatrices[" + std::to_string(i) + "]", shadow_transforms[i]);
    }
    depth_shader->set_vec3("lightPos", light_position);
    depth_shader->set_float("farPlane", far_plane);
}

void PointShadow::end_capture(int screen_width, int screen_height) {
    CHECKED_GL_CALL(glBindFramebuffer, GL_FRAMEBUFFER, 0);
    CHECKED_GL_CALL(glViewport, 0, 0, screen_width, screen_height);
}

void PointShadow::terminate() {
    if (m_fbo) {
        CHECKED_GL_CALL(glDeleteFramebuffers, 1, &m_fbo);
        CHECKED_GL_CALL(glDeleteTextures, 1, &m_depth_cubemap);
    }
}
}// namespace engine::graphics
