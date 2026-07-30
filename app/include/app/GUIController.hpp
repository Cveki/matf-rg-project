#ifndef APP_GUICONTROLLER_HPP
#define APP_GUICONTROLLER_HPP

#include <engine/core/Engine.hpp>

namespace app {
class GUIController final : public engine::core::Controller {
public:
    std::string_view name() const override {
        return "app::GUIController";
    }

private:
    void initialize() override;

    void poll_events() override;

    void draw() override;
};
}// namespace app
#endif//APP_GUICONTROLLER_HPP
