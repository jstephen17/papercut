#pragma once

#include <papercut/platform/wayland/WaylandDisplay.hpp>
#include <papercut/platform/wayland/LayerSurface.hpp>
#include <papercut/eglcontext/EGLGraphicsContext.hpp>
#include <papercut/renderer/Renderer.hpp>

#include <papercut/renderer/Font.hpp>
#include <papercut/renderer/TextRenderer.hpp>

#include <memory>
#include <cstddef>
#include <vector>

class WaylandBackend {
    public:
        ~WaylandBackend();

        bool init();
        void terminate();
        bool isReady() const;

        bool roundtrip();
        int dispatch();
        int dispatchPending();

        size_t getOutputCount() const;
        size_t getSurfaceCount() const;
    
    private:
        WaylandDisplay display;
        std::vector<std::unique_ptr<LayerSurface>> surfaces;

        EGLGraphicsContext graphicsContext;
        Renderer renderer;

        Font font;
        TextRenderer textRenderer;
};