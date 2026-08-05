#include <app/GUIController.hpp>
#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

namespace app {
namespace {
struct SceneObject {
    engine::resources::Model *model;
    glm::mat4 transform;

    void draw(const engine::resources::Shader *shader) const {
        shader->set_mat4("model", transform);
        model->draw(shader);
    }
};
}

void MainController::initialize() {
    engine::graphics::OpenGL::enable_depth_testing();
    engine::core::Controller::get<engine::platform::PlatformController>()->set_enable_cursor(false);
    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    camera->Position = glm::vec3(0.0f, 1.5f, 0.0f);

    m_scene = SceneConfig{
            .room_half = 8.0f,
            .tile_offsets = {-6.0f, -2.0f, 2.0f, 6.0f},
            .torch1_position = glm::vec3(-6.0f, 0.4f, -6.0f),
            .torch2_position = glm::vec3(6.0f, 0.4f, 6.0f),
            .trap_tile_position = glm::vec3(6.0f, 0.0f, -6.0f),
            .trap_warning_delay_seconds = 1.5f,
            .trap_sink_delay_seconds = 2.0f,
            .trap_sink_duration_seconds = 1.5f,
            .trap_sunk_hold_seconds = 4.0f,
            .trap_recover_duration_seconds = 2.0f,
            .trap_sink_depth = 3.5f,
            .trap_warning_color = glm::vec3(0.4f, 0.1f, 0.8f),
            .rubble_position = glm::vec3(-5.5f, 0.0f, 6.5f),
            .rubble_scale = 0.55f,
            .sword_shield_position = glm::vec3(-2.0f, 1.8f, -7.6f),
            .table_broken_position = glm::vec3(2.0f, 0.0f, 2.0f),
            .table_broken_scale = 1.3f,
            .barrel1_position = glm::vec3(-6.9f, 0.0f, -0.7f),
            .barrel2_position = glm::vec3(-6.9f, 0.0f, 0.7f),
            .barrel_scale = 0.5f,
            .coin_stack_positions = {glm::vec3(4.5f, 0.0f, -6.0f), glm::vec3(6.0f, 0.0f, -4.5f),
                                    glm::vec3(7.0f, 0.0f, -7.0f)},
            .cracked_wall_side_a = 2,
            .cracked_wall_offset_a = -6.0f,
            .cracked_wall_side_b = 1,
            .cracked_wall_offset_b = 6.0f,
            .shadow_far_plane = 25.0f};
}

bool MainController::loop() {
    const auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    if (platform->key(engine::platform::KEY_ESCAPE).state() == engine::platform::Key::State::JustPressed) {
        return false;
    }
    return true;
}

void MainController::update() {
    update_camera();
    update_trap();
}

void MainController::begin_draw() {
    engine::graphics::OpenGL::clear_buffers();
}

void MainController::draw() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();

    auto depth_shader = resources->shader("point_shadow_depth");
    int screen_width = static_cast<int>(graphics->perspective_params().Width);
    int screen_height = static_cast<int>(graphics->perspective_params().Height);

    graphics->point_shadow(0)->begin_capture(m_scene.torch1_position, m_scene.shadow_far_plane, depth_shader);
    draw_scene_geometry(depth_shader);
    graphics->point_shadow(0)->end_capture(screen_width, screen_height);

    graphics->point_shadow(1)->begin_capture(m_scene.torch2_position, m_scene.shadow_far_plane, depth_shader);
    draw_scene_geometry(depth_shader);
    graphics->point_shadow(1)->end_capture(screen_width, screen_height);

    graphics->bloom()->begin_capture();
    draw_scene();
    graphics->bloom()->end_capture();

    auto blur_shader = resources->shader("blur");
    auto combine_shader = resources->shader("bloom_final");
    graphics->bloom()->apply(blur_shader, combine_shader, 10);
}

void MainController::end_draw() {
    engine::core::Controller::get<engine::platform::PlatformController>()->swap_buffers();
}

void MainController::reset_trap() {
    m_trap_state = TrapState::Idle;
    m_trap_timer = 0.0f;
    m_trap_sink_offset = 0.0f;
}

void MainController::update_trap() {
    if (engine::core::Controller::get<GUIController>()->is_enabled()) {
        return;
    }

    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    float dt = platform->dt();

    if (m_trap_state == TrapState::Idle) {
        if (platform->key(engine::platform::KEY_E).state() == engine::platform::Key::State::JustPressed) {
            m_trap_state = TrapState::WarningDelay;
            m_trap_timer = 0.0f;
        }
        return;
    }

    m_trap_timer += dt;

    switch (m_trap_state) {
        case TrapState::WarningDelay: {
            if (m_trap_timer >= m_scene.trap_warning_delay_seconds) {
                m_trap_state = TrapState::WarningActive;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::WarningActive: {
            if (m_trap_timer >= m_scene.trap_sink_delay_seconds) {
                m_trap_state = TrapState::Sinking;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Sinking: {
            float t = glm::clamp(m_trap_timer / m_scene.trap_sink_duration_seconds, 0.0f, 1.0f);
            m_trap_sink_offset = -m_scene.trap_sink_depth * t;
            if (t >= 1.0f) {
                m_trap_state = TrapState::Sunk;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Sunk: {
            if (m_trap_timer >= m_scene.trap_sunk_hold_seconds) {
                m_trap_state = TrapState::Recovering;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Recovering: {
            float t = glm::clamp(m_trap_timer / m_scene.trap_recover_duration_seconds, 0.0f, 1.0f);
            m_trap_sink_offset = -m_scene.trap_sink_depth * (1.0f - t);
            if (t >= 1.0f) {
                m_trap_state = TrapState::Idle;
                m_trap_timer = 0.0f;
                m_trap_sink_offset = 0.0f;
            }
            break;
        }
        default:
            break;
    }
}

void MainController::draw_scene() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();
    auto camera = graphics->camera();
    auto shader = resources->shader("phong");
    shader->use();
    shader->set_mat4("projection", graphics->projection_matrix());
    shader->set_mat4("view", camera->view_matrix());
    shader->set_vec3("viewPos", camera->Position);

    glm::vec3 torch_color;
    switch (m_trap_state) {
        case TrapState::Idle:
        case TrapState::WarningDelay:
            torch_color = point_light_color * point_light_intensity;
            break;
        case TrapState::WarningActive:
        case TrapState::Sinking:
        case TrapState::Sunk:
            torch_color = m_scene.trap_warning_color * point_light_intensity;
            break;
        case TrapState::Recovering: {
            float t = glm::clamp(m_trap_timer / m_scene.trap_recover_duration_seconds, 0.0f, 1.0f);
            torch_color = glm::mix(m_scene.trap_warning_color, point_light_color, t) * point_light_intensity;
            break;
        }
    }

    shader->set_vec3("pointLight1.position", m_scene.torch1_position);
    shader->set_vec3("pointLight1.color", torch_color);
    shader->set_float("pointLight1.constant", 1.0f);
    shader->set_float("pointLight1.linear", 0.09f);
    shader->set_float("pointLight1.quadratic", 0.032f);

    shader->set_vec3("pointLight2.position", m_scene.torch2_position);
    shader->set_vec3("pointLight2.color", torch_color);
    shader->set_float("pointLight2.constant", 1.0f);
    shader->set_float("pointLight2.linear", 0.09f);
    shader->set_float("pointLight2.quadratic", 0.032f);

    shader->set_vec3("spotLight.position", camera->Position);
    shader->set_vec3("spotLight.direction", camera->Front);
    shader->set_float("bloomThreshold", bloom_threshold);
    shader->set_vec3("spotLight.color", glm::vec3(1.0f, 1.0f, 1.0f) * spot_light_intensity);
    shader->set_float("spotLight.cutOff", glm::cos(glm::radians(spot_light_cutoff_degrees)));
    shader->set_float("spotLight.outerCutOff", glm::cos(glm::radians(spot_light_outer_cutoff_degrees)));
    shader->set_float("spotLight.constant", 1.0f);
    shader->set_float("spotLight.linear", 0.14f);
    shader->set_float("spotLight.quadratic", 0.07f);

    shader->set_int("shadowMap1", 1);
    shader->set_int("shadowMap2", 2);
    shader->set_float("farPlane", m_scene.shadow_far_plane);
    engine::graphics::OpenGL::active_texture_cube_map(1, graphics->point_shadow(0)->depth_cubemap());
    engine::graphics::OpenGL::active_texture_cube_map(2, graphics->point_shadow(1)->depth_cubemap());

    draw_scene_geometry(shader);
}

void MainController::draw_scene_geometry(const engine::resources::Shader *shader) {
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();

    auto floor = resources->model("floor_textured");
    auto wall = resources->model("wall_textured");
    auto wall_cracked = resources->model("wall_cracked_textured");
    auto torch = resources->model("torch_textured");
    auto chest = resources->model("chest_textured");
    auto rubble = resources->model("rubble_large_textured");
    auto sword_shield = resources->model("sword_shield_broken_textured");
    auto table_broken = resources->model("table_medium_broken_textured");
    auto barrel1 = resources->model("barrel_large_textured");
    auto barrel2 = resources->model("barrel_large_decorated_textured");
    auto coin_stack = resources->model("coin_stack_small_textured");

    std::vector<SceneObject> objects;

    for (float x : m_scene.tile_offsets) {
        for (float z : m_scene.tile_offsets) {
            float y_offset = 0.0f;
            if (x == m_scene.trap_tile_position.x && z == m_scene.trap_tile_position.z) {
                y_offset = m_trap_sink_offset;
            }
            glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(x, y_offset, z));
            objects.push_back({floor, transform});
        }
    }

    for (int side = 0; side < 4; ++side) {
        float angle = glm::radians(90.0f * side);
        for (float offset : m_scene.tile_offsets) {
            glm::mat4 transform = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f));
            transform = glm::translate(transform, glm::vec3(offset, 0.0f, m_scene.room_half));
            bool is_cracked = (side == m_scene.cracked_wall_side_a && offset == m_scene.cracked_wall_offset_a) ||
                               (side == m_scene.cracked_wall_side_b && offset == m_scene.cracked_wall_offset_b);
            objects.push_back({is_cracked ? wall_cracked : wall, transform});
        }
    }

    objects.push_back({torch, glm::translate(glm::mat4(1.0f), m_scene.torch1_position)});
    objects.push_back({torch, glm::translate(glm::mat4(1.0f), m_scene.torch2_position)});

    glm::vec3 chest_position =
            glm::vec3(m_scene.trap_tile_position.x, m_trap_sink_offset, m_scene.trap_tile_position.z);
    objects.push_back({chest, glm::translate(glm::mat4(1.0f), chest_position)});

    for (const auto &coin_pos : m_scene.coin_stack_positions) {
        glm::vec3 pos = glm::vec3(coin_pos.x, coin_pos.y + m_trap_sink_offset, coin_pos.z);
        objects.push_back({coin_stack, glm::translate(glm::mat4(1.0f), pos)});
    }

    glm::mat4 rubble_transform = glm::translate(glm::mat4(1.0f), m_scene.rubble_position);
    rubble_transform = glm::scale(rubble_transform, glm::vec3(m_scene.rubble_scale));
    objects.push_back({rubble, rubble_transform});

    objects.push_back({sword_shield, glm::translate(glm::mat4(1.0f), m_scene.sword_shield_position)});

    glm::mat4 table_transform = glm::translate(glm::mat4(1.0f), m_scene.table_broken_position);
    table_transform = glm::scale(table_transform, glm::vec3(m_scene.table_broken_scale));
    objects.push_back({table_broken, table_transform});

    glm::mat4 barrel1_transform = glm::translate(glm::mat4(1.0f), m_scene.barrel1_position);
    barrel1_transform = glm::scale(barrel1_transform, glm::vec3(m_scene.barrel_scale));
    objects.push_back({barrel1, barrel1_transform});

    glm::mat4 barrel2_transform = glm::translate(glm::mat4(1.0f), m_scene.barrel2_position);
    barrel2_transform = glm::scale(barrel2_transform, glm::vec3(m_scene.barrel_scale));
    objects.push_back({barrel2, barrel2_transform});

    for (const SceneObject &object : objects) {
        object.draw(shader);
    }
}

void MainController::update_camera() {
    if (engine::core::Controller::get<GUIController>()->is_enabled()) {
        return;
    }

    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    float dt = platform->dt();
    if (platform->key(engine::platform::KEY_W).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::FORWARD, dt);
    }
    if (platform->key(engine::platform::KEY_S).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::BACKWARD, dt);
    }
    if (platform->key(engine::platform::KEY_A).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::LEFT, dt);
    }
    if (platform->key(engine::platform::KEY_D).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::RIGHT, dt);
    }
    auto mouse = platform->mouse();
    camera->rotate_camera(mouse.dx, mouse.dy);
    camera->zoom(mouse.scroll);
}
}// namespace app
