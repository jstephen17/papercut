
#include <papercut/platform/wayland/WaylandBackend.hpp>

#include <iostream>

int main() {
    WaylandBackend backend;

    if (!backend.init()) {
        return 1;
    }

    std::cout << "Papercut is connected to the desktop.\n";
    std::cout << "Press Ctrl+C to exit.\n";

    while (backend.dispatch() != -1) {
        // Process Wayland events.
    }

    backend.terminate();

    return 0;
}
