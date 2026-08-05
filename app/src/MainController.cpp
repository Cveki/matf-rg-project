#include <app/GUIController.hpp>
#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace app {
namespace {
static const float ROOM_HALF = 8.0f;
static const float TILE_OFFSETS[4] = {-6.0f, -2.0f, 2.0f, 6.0f};
static const glm::vec3 TORCH1_POSITION = glm::vec3(-6.0f, 0.4f, -6.0f);
static const glm::vec3 TORCH2_POSITION = glm::vec3(6.0f, 0.4f, 6.0f);

static const glm::vec3 TRAP_TILE_POSITION = glm::vec3(6.0f, 0.0f, -6.0f);
static const float TRAP_WARNING_DELAY_SECONDS = 1.5f;
static const float TRAP_SINK_DELAY_SECONDS = 2.0f;
static const float TRAP_SINK_DURATION_SECONDS = 1.5f;
static const float TRAP_SUNK_HOLD_SECONDS = 4.0f;
static const float TRAP_RECOVER_DURATION_SECONDS = 2.0f;
static const float TRAP_SINK_DEPTH = 3.5f;
static const glm::vec3 TRAP_WARNING_COLOR = glm::vec3(0.4f, 0.1f, 0.8f);

static const glm::vec3 RUBBLE_POSITION = glm::vec3(-5.5f, 0.0f, 6.5f);
static const float RUBBLE_SCALE = 0.55f;
static const glm::vec3 SWORD_SHIELD_POSITION = glm::vec3(-2.0f, 1.8f, -7.6f);
static const glm::vec3 TABLE_BROKEN_POSITION = glm::vec3(2.0f, 0.0f, 2.0f);
static const float TABLE_BROKEN_SCALE = 1.3f;
static const glm::vec3 BARREL1_POSITION = glm::vec3(-6.9f, 0.0f, -0.7f);
static const glm::vec3 BARREL2_POSITION = glm::vec3(-6.9f, 0.0f, 0.7f);
static const float BARREL_SCALE = 0.5f;
static const glm::vec3 COIN_STACK_POSITIONS[3] = {
        glm::vec3(4.5f, 0.0f, -6.0f),
        glm::vec3(6.0f, 0.0f, -4.5f),
        glm::vec3(7.0f, 0.0f, -7.0f)};

static const int CRACKED_WALL_SIDE_A = 2;
static const float CRACKED_WALL_OFFSET_A = -6.0f;
static const int CRACKED_WALL_SIDE_B = 1;
static const float CRACKED_WALL_OFFSET_B = 6.0f;

static const float SHADOW_FAR_PLANE = 25.0f;
}

void MainController::initialize() {
    engine::graphics::OpenGL::enable_depth_testing();
    engine::core::Controller::get<engine::platform::PlatformController>()->set_enable_cursor(false);
    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    camera->Position = glm::vec3(0.0f, 1.5f, 0.0f);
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

    graphics->begin_point_shadow_capture(0, TORCH1_POSITION, SHADOW_FAR_PLANE, depth_shader);
    draw_scene_geometry(depth_shader);
    graphics->end_point_shadow_capture(0);

    graphics->begin_point_shadow_capture(1, TORCH2_POSITION, SHADOW_FAR_PLANE, depth_shader);
    draw_scene_geometry(depth_shader);
    graphics->end_point_shadow_capture(1);

    graphics->begin_bloom_capture();
    draw_scene();
    graphics->end_bloom_capture();

    auto blur_shader = resources->shader("blur");
    uint32_t blurred_texture = graphics->bloom_blur(blur_shader, 10);

    auto combine_shader = resources->shader("bloom_final");
    graphics->draw_bloom_result(combine_shader, blurred_texture);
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
            if (m_trap_timer >= TRAP_WARNING_DELAY_SECONDS) {
                m_trap_state = TrapState::WarningActive;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::WarningActive: {
            if (m_trap_timer >= TRAP_SINK_DELAY_SECONDS) {
                m_trap_state = TrapState::Sinking;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Sinking: {
            float t = glm::clamp(m_trap_timer / TRAP_SINK_DURATION_SECONDS, 0.0f, 1.0f);
            m_trap_sink_offset = -TRAP_SINK_DEPTH * t;
            if (t >= 1.0f) {
                m_trap_state = TrapState::Sunk;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Sunk: {
            if (m_trap_timer >= TRAP_SUNK_HOLD_SECONDS) {
                m_trap_state = TrapState::Recovering;
                m_trap_timer = 0.0f;
            }
            break;
        }
        case TrapState::Recovering: {
            float t = glm::clamp(m_trap_timer / TRAP_RECOVER_DURATION_SECONDS, 0.0f, 1.0f);
            m_trap_sink_offset = -TRAP_SINK_DEPTH * (1.0f - t);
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
            torch_color = TRAP_WARNING_COLOR * point_light_intensity;
            break;
        case TrapState::Recovering: {
            float t = glm::clamp(m_trap_timer / TRAP_RECOVER_DURATION_SECONDS, 0.0f, 1.0f);
            torch_color = glm::mix(TRAP_WARNING_COLOR, point_light_color, t) * point_light_intensity;
            break;
        }
    }

    shader->set_vec3("pointLight1.position", TORCH1_POSITION);
    shader->set_vec3("pointLight1.color", torch_color);
    shader->set_float("pointLight1.constant", 1.0f);
    shader->set_float("pointLight1.linear", 0.09f);
    shader->set_float("pointLight1.quadratic", 0.032f);

    shader->set_vec3("pointLight2.position", TORCH2_POSITION);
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
    shader->set_float("farPlane", SHADOW_FAR_PLANE);
    engine::graphics::OpenGL::active_texture_cube_map(1, graphics->point_shadow_cubemap(0));
    engine::graphics::OpenGL::active_texture_cube_map(2, graphics->point_shadow_cubemap(1));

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

    for (float x : TILE_OFFSETS) {
        for (float z : TILE_OFFSETS) {
            float y_offset = 0.0f;
            if (x == TRAP_TILE_POSITION.x && z == TRAP_TILE_POSITION.z) {
                y_offset = m_trap_sink_offset;
            }
            glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y_offset, z));
            shader->set_mat4("model", model);
            floor->draw(shader);
        }
    }

    for (int side = 0; side < 4; ++side) {
        float angle = glm::radians(90.0f * side);
        for (float offset : TILE_OFFSETS) {
            glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::translate(model, glm::vec3(offset, 0.0f, ROOM_HALF));
            shader->set_mat4("model", model);
            bool is_cracked = (side == CRACKED_WALL_SIDE_A && offset == CRACKED_WALL_OFFSET_A) ||
                               (side == CRACKED_WALL_SIDE_B && offset == CRACKED_WALL_OFFSET_B);
            if (is_cracked) {
                wall_cracked->draw(shader);
            } else {
                wall->draw(shader);
            }
        }
    }

    glm::mat4 torch1_model = glm::translate(glm::mat4(1.0f), TORCH1_POSITION);
    shader->set_mat4("model", torch1_model);
    torch->draw(shader);

    glm::mat4 torch2_model = glm::translate(glm::mat4(1.0f), TORCH2_POSITION);
    shader->set_mat4("model", torch2_model);
    torch->draw(shader);

    glm::vec3 chest_position = glm::vec3(TRAP_TILE_POSITION.x, m_trap_sink_offset, TRAP_TILE_POSITION.z);
    glm::mat4 chest_model = glm::translate(glm::mat4(1.0f), chest_position);
    shader->set_mat4("model", chest_model);
    chest->draw(shader);

    for (const auto &coin_pos : COIN_STACK_POSITIONS) {
        glm::vec3 pos = glm::vec3(coin_pos.x, coin_pos.y + m_trap_sink_offset, coin_pos.z);
        glm::mat4 coin_model = glm::translate(glm::mat4(1.0f), pos);
        shader->set_mat4("model", coin_model);
        coin_stack->draw(shader);
    }

    glm::mat4 rubble_model = glm::translate(glm::mat4(1.0f), RUBBLE_POSITION);
    rubble_model = glm::scale(rubble_model, glm::vec3(RUBBLE_SCALE));
    shader->set_mat4("model", rubble_model);
    rubble->draw(shader);

    glm::mat4 sword_shield_model = glm::translate(glm::mat4(1.0f), SWORD_SHIELD_POSITION);
    shader->set_mat4("model", sword_shield_model);
    sword_shield->draw(shader);

    glm::mat4 table_broken_model = glm::translate(glm::mat4(1.0f), TABLE_BROKEN_POSITION);
    table_broken_model = glm::scale(table_broken_model, glm::vec3(TABLE_BROKEN_SCALE));
    shader->set_mat4("model", table_broken_model);
    table_broken->draw(shader);

    glm::mat4 barrel1_model = glm::translate(glm::mat4(1.0f), BARREL1_POSITION);
    barrel1_model = glm::scale(barrel1_model, glm::vec3(BARREL_SCALE));
    shader->set_mat4("model", barrel1_model);
    barrel1->draw(shader);

    glm::mat4 barrel2_model = glm::translate(glm::mat4(1.0f), BARREL2_POSITION);
    barrel2_model = glm::scale(barrel2_model, glm::vec3(BARREL_SCALE));
    shader->set_mat4("model", barrel2_model);
    barrel2->draw(shader);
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
