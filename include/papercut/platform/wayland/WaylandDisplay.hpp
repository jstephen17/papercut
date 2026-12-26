#pragma once

#include <wayland-client.h>
#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <cstdint>
#include <string>
#include <vector>

class WaylandDisplay{
    public:
        bool init();
        void terminate();

        bool bindGlobals(){return true;}
    
    private:
        struct GlobalInfo{
            uint32_t name;
            uint32_t version;
            std::string interface;
        };
    
        wl_display* display = nullptr;
        wl_registry* registry = nullptr;
        wl_compositor* compositor = nullptr;
        wl_output* output = nullptr;
        zwlr_layer_shell_v1* layerShell = nullptr;

        std::vector<GlobalInfo> globals;

        const GlobalInfo* findGlobal(const std::string& interface);

        static void global(
            void* data,
            wl_registry* registry,
            uint32_t name,
            const char* interface,
            uint32_t version
        );

        static void globalRemove(
            void* data,
            wl_registry* registry,
            uint32_t name
        );

        static const wl_registry_listener registrylistener;
};