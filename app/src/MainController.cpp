#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace app {
namespace {
const glm::vec3 TORCH_POSITION = glm::vec3(1.5f, 1.0f, -2.0f);
}

void MainController::initialize() {
    engine::graphics::OpenGL::enable_depth_testing();
    engine::core::Controller::get<engine::platform::PlatformController>()->set_enable_cursor(false);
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

void MainController::draw_scene() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();
    auto camera = graphics->camera();
    auto shader = resources->shader("phong");
    shader->use();
    shader->set_mat4("projection", graphics->projection_matrix());
    shader->set_mat4("view", camera->view_matrix());
    shader->set_vec3("viewPos", camera->Position);

    // Point light - pozicija baklje
    shader->set_vec3("pointLight.position", TORCH_POSITION);
    shader->set_vec3("pointLight.color", glm::vec3(1.0f, 0.6f, 0.2f));// narandzasta, kao vatra
    shader->set_float("pointLight.constant", 1.0f);
    shader->set_float("pointLight.linear", 0.09f);
    shader->set_float("pointLight.quadratic", 0.032f);

    // Spot light - "baterijska lampa" koja prati kameru
    shader->set_vec3("spotLight.position", camera->Position);
    shader->set_vec3("spotLight.direction", camera->Front);
    shader->set_vec3("spotLight.color", glm::vec3(1.0f, 1.0f, 1.0f));
    shader->set_float("spotLight.cutOff", glm::cos(glm::radians(25.0f)));
    shader->set_float("spotLight.outerCutOff", glm::cos(glm::radians(35.0f)));
    shader->set_float("spotLight.constant", 1.0f);
    shader->set_float("spotLight.linear", 0.09f);
    shader->set_float("spotLight.quadratic", 0.032f);

    // Pod
    auto floor = resources->model("floor");
    shader->set_vec3("objectColor", glm::vec3(0.5f, 0.5f, 0.5f));
    shader->set_mat4("model", glm::mat4(1.0f));
    floor->draw(shader);

    // Zid
    auto wall = resources->model("wall");
    shader->set_vec3("objectColor", glm::vec3(0.6f, 0.6f, 0.65f));
    glm::mat4 wall_transform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -2.0f));
    shader->set_mat4("model", wall_transform);
    wall->draw(shader);

    // Baklja - vizuelni marker gde je point light
    auto torch = resources->model("torch");
    shader->set_vec3("objectColor", glm::vec3(0.3f, 0.2f, 0.1f));
    glm::mat4 torch_transform = glm::translate(glm::mat4(1.0f), TORCH_POSITION);
    shader->set_mat4("model", torch_transform);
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
