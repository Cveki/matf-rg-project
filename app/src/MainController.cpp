#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace app {
namespace {
const float ROOM_HALF = 8.0f;
const float TILE_OFFSETS[4] = {-6.0f, -2.0f, 2.0f, 6.0f};
const glm::vec3 TORCH1_POSITION = glm::vec3(-6.0f, 0.3f, -6.0f);
const glm::vec3 TORCH2_POSITION = glm::vec3(6.0f, 0.3f, 6.0f);

const glm::vec3 TRAP_TILE_POSITION = glm::vec3(6.0f, 0.0f, -6.0f);
const float TRAP_WARNING_DELAY_SECONDS = 1.5f;
const float TRAP_SINK_DELAY_SECONDS = 2.0f;
const float TRAP_SINK_DURATION_SECONDS = 1.5f;
const float TRAP_SUNK_HOLD_SECONDS = 4.0f;
const float TRAP_RECOVER_DURATION_SECONDS = 2.0f;
const float TRAP_SINK_DEPTH = 3.5f;
const glm::vec3 TRAP_WARNING_COLOR = glm::vec3(0.4f, 0.1f, 0.8f);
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
    draw_scene();
}

void MainController::end_draw() {
    engine::core::Controller::get<engine::platform::PlatformController>()->swap_buffers();
}

void MainController::update_trap() {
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
    shader->set_vec3("spotLight.color", glm::vec3(1.0f, 1.0f, 1.0f) * spot_light_intensity);
    shader->set_float("spotLight.cutOff", glm::cos(glm::radians(spot_light_cutoff_degrees)));
    shader->set_float("spotLight.outerCutOff", glm::cos(glm::radians(spot_light_outer_cutoff_degrees)));
    shader->set_float("spotLight.constant", 1.0f);
    shader->set_float("spotLight.linear", 0.14f);
    shader->set_float("spotLight.quadratic", 0.07f);

    auto floor = resources->model("floor_textured");
    auto wall = resources->model("wall_textured");
    auto torch = resources->model("torch_textured");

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
            wall->draw(shader);
        }
    }

    glm::mat4 torch1_model = glm::translate(glm::mat4(1.0f), TORCH1_POSITION);
    shader->set_mat4("model", torch1_model);
    torch->draw(shader);

    glm::mat4 torch2_model = glm::translate(glm::mat4(1.0f), TORCH2_POSITION);
    shader->set_mat4("model", torch2_model);
    torch->draw(shader);
}

void MainController::update_camera() {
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
