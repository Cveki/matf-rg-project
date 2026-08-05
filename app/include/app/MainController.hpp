#ifndef MAINCONTROLLER_HPP
#define MAINCONTROLLER_HPP
#include <engine/core/Engine.hpp>
#include <glm/glm.hpp>

namespace engine::resources {
class Shader;
}

namespace app {
struct SceneConfig {
    float room_half;
    float tile_offsets[4];
    glm::vec3 torch1_position;
    glm::vec3 torch2_position;

    glm::vec3 trap_tile_position;
    float trap_warning_delay_seconds;
    float trap_sink_delay_seconds;
    float trap_sink_duration_seconds;
    float trap_sunk_hold_seconds;
    float trap_recover_duration_seconds;
    float trap_sink_depth;
    glm::vec3 trap_warning_color;

    glm::vec3 rubble_position;
    float rubble_scale;
    glm::vec3 sword_shield_position;
    glm::vec3 table_broken_position;
    float table_broken_scale;
    glm::vec3 barrel1_position;
    glm::vec3 barrel2_position;
    float barrel_scale;
    glm::vec3 coin_stack_positions[3];

    int cracked_wall_side_a;
    float cracked_wall_offset_a;
    int cracked_wall_side_b;
    float cracked_wall_offset_b;

    float shadow_far_plane;
};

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

    SceneConfig m_scene{};
    TrapState m_trap_state = TrapState::Idle;
    float m_trap_timer = 0.0f;
    float m_trap_sink_offset = 0.0f;
};
}// namespace app
#endif//MAINCONTROLLER_HPP
