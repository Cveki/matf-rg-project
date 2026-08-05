#ifndef MAINCONTROLLER_HPP
#define MAINCONTROLLER_HPP
#include <engine/core/Engine.hpp>
#include <glm/glm.hpp>

namespace engine::resources {
class Shader;
}

namespace app {
class MainController final : public engine::core::Controller {
public:
    std::string_view name() const override {
        return "app::MainController";
    }

    glm::vec3 point_light_color = glm::vec3(1.0f, 0.6f, 0.2f);
    float point_light_intensity = 1.0f;
    float spot_light_intensity = 0.25f;
    float spot_light_cutoff_degrees = 15.0f;
    float spot_light_outer_cutoff_degrees = 22.0f;
    float bloom_threshold = 3.5f;

    void reset_trap();

private:
    enum class TrapState {
        Idle,
        WarningDelay,
        WarningActive,
        Sinking,
        Sunk,
        Recovering
    };

    void initialize() override;
    bool loop() override;
    void update() override;
    void begin_draw() override;
    void draw() override;
    void end_draw() override;
    void draw_scene();
    void draw_scene_geometry(const engine::resources::Shader *shader);
    void update_camera();
    void update_trap();

    TrapState m_trap_state = TrapState::Idle;
    float m_trap_timer = 0.0f;
    float m_trap_sink_offset = 0.0f;
};
}// namespace app
#endif//MAINCONTROLLER_HPP
