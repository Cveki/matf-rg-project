#include <app/GUIController.hpp>
#include <app/MainController.hpp>
#include <engine/core/Engine.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <imgui.h>

namespace app {
void GUIController::initialize() {
    set_enable(false);
}

void GUIController::poll_events() {
    const auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    if (platform->key(engine::platform::KeyId::KEY_F2).state() == engine::platform::Key::State::JustPressed) {
        bool new_state = !is_enabled();
        set_enable(new_state);
        platform->set_enable_cursor(new_state);
        if (new_state) {
            engine::core::Controller::get<app::MainController>()->reset_trap();
        }
    }
}

void GUIController::draw() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto main_controller = engine::core::Controller::get<app::MainController>();
    graphics->begin_gui();
    ImGui::SetNextWindowSize(ImVec2(420, 260), ImGuiCond_FirstUseEver);
    ImGui::Begin("Lighting settings");
    ImGui::ColorEdit3("Torch color", &main_controller->point_light_color.x);
    ImGui::SliderFloat("Torch intensity", &main_controller->point_light_intensity, 0.0f, 3.0f);
    ImGui::SliderFloat("Spotlight intensity", &main_controller->spot_light_intensity, 0.0f, 1.0f);
    ImGui::SliderFloat("Spotlight cutoff", &main_controller->spot_light_cutoff_degrees, 5.0f, 60.0f);
    ImGui::SliderFloat("Spotlight outer cutoff", &main_controller->spot_light_outer_cutoff_degrees, 5.0f, 70.0f);
    ImGui::SliderFloat("Bloom threshold", &main_controller->bloom_threshold, 0.5f, 6.0f);
    ImGui::End();
    graphics->end_gui();
}
}// namespace app
