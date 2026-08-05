#ifndef BLOOM_HPP
#define BLOOM_HPP

#include <cstdint>

namespace engine::resources {
class Shader;
}

namespace engine::graphics {
class Bloom {
public:
    void initialize(int width, int height);

    void resize(int width, int height);

    void begin_capture();

    void end_capture();

    void apply(const resources::Shader *blur_shader, const resources::Shader *combine_shader, int amount = 10);

    void terminate();

private:
    void create_buffers(int width, int height);

    void destroy_buffers();

    uint32_t blur(const resources::Shader *blur_shader, int amount);

    void render_result(const resources::Shader *combine_shader, uint32_t blurred_bright_texture);

    int m_width{0};
    int m_height{0};

    uint32_t m_hdr_fbo{0};
    uint32_t m_color_buffers[2]{0, 0};
    uint32_t m_depth_rbo{0};

    uint32_t m_pingpong_fbo[2]{0, 0};
    uint32_t m_pingpong_buffer[2]{0, 0};

    uint32_t m_quad_vao{0};
    uint32_t m_quad_vbo{0};
};
}// namespace engine::graphics
#endif//BLOOM_HPP
