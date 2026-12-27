#pragma once

#include <wayland-client.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

class WaylandDisplay{
    public:
        bool init();
        void terminate();
        
        bool bindGlobals();
        void unbindGlobals();
        
    private:
        struct GlobalInfo{
            uint32_t name;
            uint32_t version;
            std::string interface;
        };

        struct Output {
            uint32_t registryName = 0;
            uint32_t version = 0;

            wl_output* proxy = nullptr;

            std::string name;
            std::string description;

            std::string make;
            std::string model;

            int32_t x = 0;
            int32_t y = 0;

            int32_t physicalWidth = 0;
            int32_t physicalHeight = 0;

            int32_t width = 0;
            int32_t height = 0;

            int32_t refreshRate = 0;
            int32_t scale = 1;
            int32_t transform = 0;

            bool hasCurrentMode = false;
            bool initialStateComplete = false;
        };
    
        wl_display* display = nullptr;
        wl_registry* registry = nullptr;
        wl_compositor* compositor = nullptr;
        zwlr_layer_shell_v1* layerShell = nullptr;

        std::vector<std::unique_ptr<Output>> outputs;

        std::vector<GlobalInfo> globals;

        const GlobalInfo* findFirstGlobal(const std::string& interface);
        std::vector<const GlobalInfo*> findEveryGlobal(const std::string& interface);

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

        static void outputGeometry(
            void*, wl_output*,
            int32_t, int32_t,
            int32_t, int32_t,
            int32_t,
            const char*, const char*,
            int32_t
        );

        static void outputMode(
            void*, wl_output*,
            uint32_t,
            int32_t, int32_t,
            int32_t
        );

        static void outputDone(void*, wl_output*);

        static void outputScale(
            void*, wl_output*, int32_t
        );

        static void outputName(
            void*, wl_output*, const char*
        );

        static void outputDescription(
            void*, wl_output*, const char*
        );

        static const wl_output_listener outputListener;
        static const wl_registry_listener registrylistener;
};