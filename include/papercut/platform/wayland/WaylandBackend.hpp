#pragma once

#include <papercut/platform/wayland/WaylandDisplay.hpp>
#include <papercut/platform/wayland/LayerSurface.hpp>

#include <memory>
#include <cstddef>
#include <vector>

class WaylandBackend {
private:
    WaylandDisplay display;

    std::vector<std::unique_ptr<LayerSurface>> surfaces;

public:
    bool init();
    void terminate();
    bool isReady() const;

    bool roundtrip();
    int dispatch();
    int dispatchPending();

    size_t getOutputCount() const;
    size_t getSurfaceCount() const;
};