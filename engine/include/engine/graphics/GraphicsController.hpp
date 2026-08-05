#ifndef GRAPHICSCONTROLLER_HPP
#define GRAPHICSCONTROLLER_HPP

#include <engine/core/Controller.hpp>
#include <engine/graphics/Bloom.hpp>
#include <engine/graphics/PointShadow.hpp>
#include <engine/graphics/Camera.hpp>
#include <engine/platform/PlatformEventObserver.hpp>

struct ImGuiContext;

namespace engine::resources {
class Skybox;

class Shader;
}// namespace engine::resources

namespace engine::graphics {
struct PerspectiveMatrixParams {
    float FOV;
    float Width;
    float Height;
    float Near;
    float Far;
};

struct OrthographicMatrixParams {
    float Left;
    float Right;
    float Bottom;
    float Top;
    float Near;
    float Far;
};

enum ProjectionType {
    Perspective,
    Orthographic
};

class GraphicsController final : public core::Controller {
public:
    std::string_view name() const override;

    void begin_gui();

    void end_gui();

    void draw_skybox(const resources::Shader *shader, const resources::Skybox *skybox);

    void begin_bloom_capture();

    void end_bloom_capture();

    uint32_t bloom_blur(const resources::Shader *blur_shader, int amount = 10);

    void draw_bloom_result(const resources::Shader *combine_shader, uint32_t blurred_bright_texture);

    Camera *camera() {
        return &m_camera;
    }

    template<ProjectionType type = Perspective>
    glm::mat4 projection_matrix() const {
        if constexpr (type == Perspective) {
            return glm::perspective(m_perspective_params.FOV,
                                    m_perspective_params.Width / m_perspective_params.Height,
                                    m_perspective_params.Near, m_perspective_params.Far);
        } else {
            return glm::ortho(m_ortho_params.Left, m_ortho_params.Right, m_ortho_params.Bottom, m_ortho_params.Top,
                              m_ortho_params.Near, m_ortho_params.Far);
        }
    }

    glm::mat4 projection_matrix(ProjectionType type = Perspective) const {
        switch (type) {
            case Perspective: return projection_matrix<Perspective>();
            case Orthographic: return projection_matrix<Orthographic>();
            default: RG_SHOULD_NOT_REACH_HERE("Unsupported type");
        }
    }

    PerspectiveMatrixParams &perspective_params() {
        return m_perspective_params;
    }

    const PerspectiveMatrixParams &perspective_params() const {
        return m_perspective_params;
    }

    OrthographicMatrixParams &orthographic_params() {
        return m_ortho_params;
    }

    const OrthographicMatrixParams &orthographic_params() const {
        return m_ortho_params;
    }

    void resize_bloom_buffers(int width, int height);

    void begin_point_shadow_capture(int index, const glm::vec3 &light_position, float far_plane,
                                    const resources::Shader *depth_shader);

    void end_point_shadow_capture(int index);

    uint32_t point_shadow_cubemap(int index) const;

private:
    void initialize() override;

    void terminate();

    PerspectiveMatrixParams m_perspective_params{};
    OrthographicMatrixParams m_ortho_params{};

    glm::mat4 m_projection_matrix{};
    Camera m_camera{};
    ImGuiContext *m_imgui_context{};
    Bloom m_bloom{};
    PointShadow m_point_shadows[2]{};
};

class GraphicsPlatformEventObserver final : public platform::PlatformEventObserver {
public:
    explicit GraphicsPlatformEventObserver(GraphicsController *graphics)
        : m_graphics(graphics) {
    }

    void on_window_resize(int width, int height) override;

private:
    GraphicsController *m_graphics;
};
}// namespace engine::graphics
#endif//GRAPHICSCONTROLLER_HPP
