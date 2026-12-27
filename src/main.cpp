#include <iostream>
#include <papercut/platform/wayland/WaylandDisplay.hpp>

int main() {
    std::cout << "ASCII Wallpaper Engine\n";
    
    WaylandDisplay display;
    
    if(!display.init()){
        return 1;
    }
    display.bindGlobals();
    display.terminate();
    return 0;
}
