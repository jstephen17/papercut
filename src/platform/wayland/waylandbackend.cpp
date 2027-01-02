#include <papercut/platform/wayland/WaylandBackend.hpp>

#include <glad/glad.h>

#include <algorithm>
#include <iostream>
#include <string>

WaylandBackend::~WaylandBackend() {
    terminate();
}

bool WaylandBackend::init(
    const std::vector<std::string>& lines,
    const std::vector<std::vector<RGBColor>>& colors,
    bool colorEnabled,
    std::string font_path,
    unsigned int font_size,
    const BackgroundColor& backgroundColor
) {
    if (graphicsContext.isInitialized() || !surfaces.empty()) {
        std::cerr << "Wayland backend is already initialized.\n";
        return false;
    }

    if (lines.empty()) {
        std::cerr << "Cannot display empty ASCII output.\n";
        return false;
    }

    if (lines.size() != colors.size()) {
        std::cerr << "ASCII character and color grid dimensions do not match.\n";
        return false;
    }

    for (std::size_t row = 0; row < lines.size(); ++row) {
        if (lines[row].size() != colors[row].size()) {
            std::cerr << "ASCII character and color grid dimensions do not match.\n";
            return false;
        }
    }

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

    // Create a background layer surface for each detected output.
    // The current MVP renders through the first output only.
    for (const auto& output : outputs) {
        auto surface = std::make_unique<LayerSurface>();

        if (!surface->init(
                display.getCompositor(),
                display.getLayerShell(),
                output.get())) {
            std::cerr << "Failed to initialize layer surface.\n";
            terminate();
            return false;
        }

        surfaces.push_back(std::move(surface));
    }

    if (!display.roundtrip() || !isReady()) {
        std::cerr << "Wayland layer surfaces were not configured.\n";
        terminate();
        return false;
    }

    LayerSurface& target = *surfaces.front();

    if (!graphicsContext.init(
            display.getDisplay(),
            target.getSurface(),
            static_cast<int>(target.getWidth()),
            static_cast<int>(target.getHeight()))) {
        std::cerr << "Failed to initialize EGL graphics context.\n";
        terminate();
        return false;
    }

    // All OpenGL resources must be created after EGL has made its context current.
    if (!graphicsContext.makeCurrent()) {
        terminate();
        return false;
    }

    glViewport(
        0,
        0,
        static_cast<GLsizei>(target.getWidth()),
        static_cast<GLsizei>(target.getHeight())
    );

    if (!font.loadFromFile(font_path.c_str(), font_size)) {
        std::cerr << "Failed to load Papercut font: " << font_path << '\n';
        terminate();
        return false;
    }

    if (!textRenderer.init()) {
        std::cerr << "Failed to initialize text renderer.\n";
        terminate();
        return false;
    }

    if (!render(lines, colors, colorEnabled, backgroundColor)) {
        terminate();
        return false;
    }

    return true;
}

bool WaylandBackend::render(
    const std::vector<std::string>& lines,
    const std::vector<std::vector<RGBColor>>& colors,
    bool colorEnabled,
    const BackgroundColor& backgroundColor
) {
    if (!graphicsContext.isInitialized() || !font.isLoaded() ||
        !textRenderer.isInitialized() || surfaces.empty()) {
        return false;
    }

    const float screenWidth = static_cast<float>(surfaces.front()->getWidth());
    const float screenHeight = static_cast<float>(surfaces.front()->getHeight());

    const Glyph* referenceGlyph = font.getGlyph('M');
    if (!referenceGlyph || referenceGlyph->advance == 0 ||
        font.getLineHeight() <= 0.0f) {
        std::cerr << "Loaded font has invalid monospace metrics.\n";
        return false;
    }

    size_t columnCount = 0;
    for (const auto& line : lines) {
        columnCount = std::max(columnCount, line.size());
    }

    const float textWidth =
        static_cast<float>(columnCount) *
        static_cast<float>(referenceGlyph->advance);

    const float textHeight =
        static_cast<float>(lines.size()) * font.getLineHeight();

    if (textWidth <= 0.0f || textHeight <= 0.0f) {
        std::cerr << "ASCII output has invalid dimensions.\n";
        return false;
    }

    const float scale = std::min(
        1.0f,
        std::min(screenWidth / textWidth, screenHeight / textHeight)
    );

    std::string block;
    for (size_t i = 0; i < lines.size(); ++i) {
        block += lines[i];
        if (i + 1 < lines.size()) {
            block += '\n';
        }
    }

    TextLayout layout;
    layout.scale = scale;
    layout.lineSpacing = 1.0f;
    layout.wrapMode = TextWrapMode::None;
    layout.alignment = TextAlignment::Left;

    const float scaledWidth = textWidth * scale;
    const float scaledHeight = textHeight * scale;
    const float x = (screenWidth - scaledWidth) * 0.5f;
    const float y = (screenHeight - scaledHeight) * 0.5f;

    glViewport(
        0,
        0,
        static_cast<GLsizei>(screenWidth),
        static_cast<GLsizei>(screenHeight)
    );
    
    glClearColor(
        backgroundColor.r,
        backgroundColor.g,
        backgroundColor.b,
        1.0f
    );
    glClear(GL_COLOR_BUFFER_BIT);

    if (colorEnabled) {
        textRenderer.drawColoredTextBlock(
            font,
            lines,
            colors,
            x,
            y,
            screenWidth,
            screenHeight,
            layout
        );
    } else {
        textRenderer.drawTextBlock(
            font,
            block,
            x,
            y,
            screenWidth,
            screenHeight,
            layout,
            0.88f,
            0.90f,
            0.94f
        );
    }

    return graphicsContext.swapBuffers();
}

void WaylandBackend::terminate() {
    // GL resources must be released while the EGL context still exists.
    if (graphicsContext.isInitialized()) {
        graphicsContext.makeCurrent();
    }

    textRenderer.terminate();
    font.terminate();

    graphicsContext.terminate();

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

int WaylandBackend::dispatch() {
    return display.dispatch();
}

wl_display* WaylandBackend::getDisplay() const {
    return display.getDisplay();
}

size_t WaylandBackend::getOutputCount() const {
    return display.getOutputs().size();
}

size_t WaylandBackend::getSurfaceCount() const {
    return surfaces.size();
}
