#pragma once

#include <papercut/platform/wayland/WaylandDisplay.hpp>
#include <papercut/platform/wayland/LayerSurface.hpp>
#include <papercut/eglcontext/EGLGraphicsContext.hpp>
#include <papercut/renderer/Font.hpp>
#include <papercut/renderer/TextRenderer.hpp>
#include <papercut/converter/ASCIICharacter.hpp>
#include <papercut/renderer/BackgroundColor.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class WaylandBackend {
public:
    WaylandBackend() = default;
    ~WaylandBackend();

    WaylandBackend(const WaylandBackend&) = delete;
    WaylandBackend& operator=(const WaylandBackend&) = delete;

    bool init(
        const std::vector<std::string>& lines,
        const std::vector<std::vector<RGBColor>>& colors,
        bool colorEnabled,
        std::string font_path,
        unsigned int font_size, 
        const BackgroundColor& backgroundColor = {}
    );

    void terminate();

    bool isReady() const;
    int dispatch();

    wl_display* getDisplay() const;

    size_t getOutputCount() const;
    size_t getSurfaceCount() const;

private:
    bool render(
        const std::vector<std::string>& lines,
        const std::vector<std::vector<RGBColor>>& colors,
        bool colorEnabled,
        const BackgroundColor& backgroundColor = {}
    );

    WaylandDisplay display;
    std::vector<std::unique_ptr<LayerSurface>> surfaces;

    EGLGraphicsContext graphicsContext;
    Font font;
    TextRenderer textRenderer;
};
