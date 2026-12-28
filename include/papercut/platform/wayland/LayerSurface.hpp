#pragma once

#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <papercut/platform/wayland/Output.hpp>

#include <cstdint>

class LayerSurface {

    public:
        bool init(
            wl_compositor* compositor,
            zwlr_layer_shell_v1* layerShell,
            Output* output
        );

        bool isReady() const;
        bool isSurfaceClosed() const;

        uint32_t getWidth() const;
        uint32_t getHeight() const;

        wl_surface* getSurface() const;

        void terminate();
    
    private:
        wl_surface* surface = nullptr;
        zwlr_layer_surface_v1* layerSurface = nullptr;

        Output* output = nullptr;

        uint32_t width = 0;
        uint32_t height = 0;

        bool isConfigured = false;
        bool isClosed = false;

        static void configure(
            void* data,
            zwlr_layer_surface_v1* layerSurface,
            uint32_t serial,
            uint32_t width,
            uint32_t height
        );

        static void closed(
            void* data,
            zwlr_layer_surface_v1*
        );

        static const zwlr_layer_surface_v1_listener listener;
};