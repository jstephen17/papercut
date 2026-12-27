
#include <papercut/platform/wayland/WaylandBackend.hpp>

#include <iostream>
#include <memory>

bool WaylandBackend::init() {
    if (!display.init()) {
        std::cerr << "Failed to initialize Wayland display.\n";
        return false;
    }

    if (!display.bindGlobals()) {
        std::cerr << "Failed to bind Wayland globals.\n";
        terminate();
        return false;
    }

    const auto& outputs = display.getOutputs();

    if (outputs.empty()) {
        std::cerr << "No Wayland outputs available.\n";
        terminate();
        return false;
    }

    for (const auto& output : outputs) {
        auto surface = std::make_unique<LayerSurface>();

        if (!surface->init(
            display.getCompositor(),
            display.getLayerShell(),
            output.get()
        )) {
            std::cerr << "Failed to initialize layer surface.\n";
            terminate();
            return false;
        }

        surfaces.push_back(std::move(surface));
    }

    if (!display.roundtrip()) {
        std::cerr << "Failed to receive Wayland configure events.\n";
        terminate();
        return false;
    }

    if (!isReady()) {
        std::cerr << "Not all layer surfaces were configured.\n";
        terminate();
        return false;
    }

    std::cout << "Papercut Wayland backend initialized.\n"
              << "Outputs: " << getOutputCount() << '\n'
              << "Surfaces: " << getSurfaceCount() << '\n';

    return true;
}

void WaylandBackend::terminate() {
    for (auto& surface : surfaces) {
        if (surface) {
            surface->terminate();
        }
    }

    surfaces.clear();

    display.terminate();
}

bool WaylandBackend::isReady() const {
    if (surfaces.empty()) {
        return false;
    }

    for (const auto& surface : surfaces) {
        if (!surface || !surface->isReady()) {
            return false;
        }
    }

    return true;
}

bool WaylandBackend::roundtrip() {
    return display.roundtrip();
}

int WaylandBackend::dispatch() {
    return display.dispatch();
}

int WaylandBackend::dispatchPending() {
    return display.dispatchPending();
}

size_t WaylandBackend::getOutputCount() const {
    return display.getOutputs().size();
}

size_t WaylandBackend::getSurfaceCount() const {
    return surfaces.size();
}
