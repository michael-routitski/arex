#ifndef AREX_MENU_APP_HPP
#define AREX_MENU_APP_HPP

#include <arex/menu_actions.hpp>
#include <arex/menu_options.hpp>
#include <arex/menu_navigator.hpp>

namespace arex {

enum class MenuMode : std::uint8_t {
    Navigation = 0,
    FileActions,
    DirectoryActions,
    TerminalInput,
    Options
};

class MenuApp {
public:
    MenuApp();
    ~MenuApp() = default;

    int run(int argc, char** argv);

private:
    MenuNavigator _navigator;
    MenuActions _actions;
    MenuOptions _options;
    MenuMode _mode{MenuMode::Navigation};
    MenuMode _terminal_input_return_mode{
        MenuMode::Navigation
    };
};

} // namespace arex

#endif // AREX_MENU_APP_HPP
