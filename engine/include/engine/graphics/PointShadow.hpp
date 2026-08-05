#ifndef POINTSHADOW_HPP
#define POINTSHADOW_HPP

#include <cstdint>
#include <glm/glm.hpp>

namespace engine::resources {
class Shader;
}

namespace engine::graphics {
class PointShadow {
public:
    void initialize(int resolution);

    void begin_capture(const glm::vec3 &light_position, float far_plane, const resources::Shader *depth_shader);

    void end_capture(int screen_width, int screen_height);

    uint32_t depth_cubemap() const {
        return m_depth_cubemap;
    }

    void terminate();

private:
    uint32_t m_fbo{0};
    uint32_t m_depth_cubemap{0};
    int m_resolution{1024};
};
}// namespace engine::graphics
#endif//POINTSHADOW_HPP
