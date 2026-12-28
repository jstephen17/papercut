#pragma once

#include <wayland-client.h>
#include <wayland-client-protocol.h>
#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

#include <papercut/platform/wayland/Output.hpp>

class WaylandDisplay{
    public:
        ~WaylandDisplay();
        bool init();
        void terminate();
        
        bool bindGlobals();
        void unbindGlobals();

        wl_compositor* getCompositor() const;
        zwlr_layer_shell_v1* getLayerShell() const;

        const std::vector<std::unique_ptr<Output>>& getOutputs() const;
        wl_display* getDisplay() const;

        bool roundtrip();
        int dispatch();
        int dispatchPending();
        
    private:
        struct GlobalInfo{
            uint32_t name;
            uint32_t version;
            std::string interface;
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