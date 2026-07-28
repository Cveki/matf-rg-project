#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace app {
namespace {
const float ROOM_HALF = 4.0f;
const float WALL_STRETCH = 2.0f;
const glm::vec3 TORCH1_POSITION = glm::vec3(-3.0f, 0.3f, -3.0f);
const glm::vec3 TORCH2_POSITION = glm::vec3(3.0f, 0.3f, 3.0f);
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

    shader->set_vec3("pointLight1.position", TORCH1_POSITION);
    shader->set_vec3("pointLight1.color", glm::vec3(1.0f, 0.6f, 0.2f));
    shader->set_float("pointLight1.constant", 1.0f);
    shader->set_float("pointLight1.linear", 0.09f);
    shader->set_float("pointLight1.quadratic", 0.032f);

    shader->set_vec3("pointLight2.position", TORCH2_POSITION);
    shader->set_vec3("pointLight2.color", glm::vec3(1.0f, 0.6f, 0.2f));
    shader->set_float("pointLight2.constant", 1.0f);
    shader->set_float("pointLight2.linear", 0.09f);
    shader->set_float("pointLight2.quadratic", 0.032f);

    shader->set_vec3("spotLight.position", camera->Position);
    shader->set_vec3("spotLight.direction", camera->Front);
    shader->set_vec3("spotLight.color", glm::vec3(1.0f, 1.0f, 1.0f));
    shader->set_float("spotLight.cutOff", glm::cos(glm::radians(25.0f)));
    shader->set_float("spotLight.outerCutOff", glm::cos(glm::radians(35.0f)));
    shader->set_float("spotLight.constant", 1.0f);
    shader->set_float("spotLight.linear", 0.09f);
    shader->set_float("spotLight.quadratic", 0.032f);

    auto floor = resources->model("floor_textured");
    auto wall = resources->model("wall_textured");
    auto torch = resources->model("torch_textured");

    for (float x : {-2.0f, 2.0f}) {
        for (float z : {-2.0f, 2.0f}) {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, z));
            shader->set_mat4("model", model);
            floor->draw(shader);
        }
    }

    for (int side = 0; side < 4; ++side) {
        float angle = glm::radians(90.0f * side);
        glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, ROOM_HALF));
        model = glm::scale(model, glm::vec3(WALL_STRETCH, 1.0f, 1.0f));
        shader->set_mat4("model", model);
        wall->draw(shader);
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
