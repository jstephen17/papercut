#include <papercut/platform/wayland/LayerSurface.hpp>
#include <iostream>

void LayerSurface::configure(
    void* data,
    zwlr_layer_surface_v1* layerSurface,
    uint32_t serial,
    uint32_t width,
    uint32_t height
){
    auto* self = static_cast<LayerSurface*>(data);

    if(!self) return;

    zwlr_layer_surface_v1_ack_configure(
        layerSurface,
        serial
    );

    self->width = width;
    self->height = height;

    if (!self->isConfigured) {
        std::cout
            << "Layer surface configured: "
            << width << "x" << height
            << '\n';
    } else {
        
    }

    self->isConfigured = true;
}

void LayerSurface::closed(
    void* data,
    zwlr_layer_surface_v1*
){
    auto* self = static_cast<LayerSurface*>(data);

    if(!self) return;

    self->isClosed = true;
    self->isConfigured = false;

    std::cout << "Layer surface was closed by the compositor.\n";
}

const zwlr_layer_surface_v1_listener LayerSurface::listener = {
    LayerSurface::configure,
    LayerSurface::closed
};

bool LayerSurface::init(
    wl_compositor* compositor,
    zwlr_layer_shell_v1* layerShell,
    Output* output
){
    if(!compositor || !layerShell || !output || !output->proxy){
        std::cerr << "Invalid arguments for LayerSurface initialization.\n";
        return false;
    }

    this->output = output;

    surface = wl_compositor_create_surface(compositor);

    if(!surface){
        std::cerr << "Failed to create a surface with wl_compositor.\n";
        terminate();
        return false;
    }

    wl_region* emptyRegion = wl_compositor_create_region(compositor);

    wl_surface_set_input_region(surface, emptyRegion);

    wl_region_destroy(emptyRegion);

    layerSurface = zwlr_layer_shell_v1_get_layer_surface(
        layerShell,
        surface,
        output->proxy,
        ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND,
        "papercut"
    );

    if(!layerSurface){
        std::cerr << "Failed to create a layer background surface.\n";
        terminate();
        return false;
    }

    zwlr_layer_surface_v1_set_anchor(
        layerSurface,
        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT
    );

    zwlr_layer_surface_v1_set_size(
        layerSurface,
        0,
        0
    );

    zwlr_layer_surface_v1_set_exclusive_zone(
        layerSurface,
        -1
    );

    zwlr_layer_surface_v1_set_keyboard_interactivity(
        layerSurface,
        ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE
    );

    if(zwlr_layer_surface_v1_add_listener(
        layerSurface,
        &listener,
        this
    ) < 0){
        std::cerr << "Failed to register layer surface listener.\n";
        terminate();
        return false;
    }

    wl_surface_commit(surface);

    return true;
}

void LayerSurface::terminate(){
    if(layerSurface){
        zwlr_layer_surface_v1_destroy(layerSurface);
        layerSurface = nullptr;
    }

    if(surface){
        wl_surface_destroy(surface);
        surface = nullptr;
    }

    output = nullptr;

    width = 0;
    height = 0;

    isConfigured = false;
    isClosed = false;
}

bool LayerSurface::isReady() const {
    return isConfigured && !isClosed;
}

bool LayerSurface::isSurfaceClosed() const {
    return isClosed;
}

uint32_t LayerSurface::getWidth() const {
    return width;
}

uint32_t LayerSurface::getHeight() const {
    return height;
}

wl_surface* LayerSurface::getSurface() const {
    return surface;
}
