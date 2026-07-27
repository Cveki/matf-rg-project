#ifndef APP_HPP
#define APP_HPP
#include <engine/core/Engine.hpp>
namespace app {
class App final : public engine::core::App {
    void app_setup() override;
};
}// namespace app
#endif//APP_HPP
