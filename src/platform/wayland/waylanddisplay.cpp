#include <papercut/platform/wayland/WaylandDisplay.hpp>
#include <iostream>

WaylandDisplay::~WaylandDisplay(){
    terminate();
}

void WaylandDisplay::global(
    void* data,
    wl_registry* registry,
    uint32_t name,
    const char* interface,
    uint32_t version
){
    auto* self = static_cast<WaylandDisplay*>(data);

    if(!self) return;

    self->globals.push_back(
        {
            name,
            version,
            interface
        }
    );

    std::cout << "Discovered Wayland Global: \n";
    std::cout << " Interface: " << interface << "\n";
    std::cout << " Name: " << name << "\n";
    std::cout << " Version: " << version << "\n";

}

void WaylandDisplay::globalRemove(
    void* data,
    wl_registry* registry,
    uint32_t name
){
    auto* self = static_cast<WaylandDisplay*>(data);

    if(!self) return;

    for(auto it = self->globals.begin(); it != self->globals.end(); ++it){
        if(it->name == name){
            std::cout << "Wayland global removed: "
                        << it->interface << "\n";

            self->globals.erase(it);
            break;
        }
    }
}


const wl_registry_listener WaylandDisplay::registrylistener = {
    WaylandDisplay::global,
    WaylandDisplay::globalRemove
};


void WaylandDisplay::outputGeometry(
    void* data,
    wl_output* output,
    int32_t x,
    int32_t y,
    int32_t physical_width,
    int32_t physical_height,
    int32_t subpixel,
    const char* make,
    const char* model,
    int32_t transform
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    self->x = x;
    self->y = y;

    self->physicalWidth = physical_width;
    self->physicalHeight = physical_height;

    self->make = make ? make : "";
    self->model = model ? model : "";

    self->transform = transform;
}

void WaylandDisplay::outputMode(
    void* data,
    wl_output* output,
    uint32_t flags,
    int32_t width,
    int32_t height,
    int32_t refresh
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    if(flags & WL_OUTPUT_MODE_CURRENT){
        self->width = width;
        self->height = height;
        self->refreshRate = refresh;

        self->hasCurrentMode = true;
    }
}

void WaylandDisplay::outputDone(
    void* data,
    wl_output* output
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    self->initialStateComplete = true;
}

void WaylandDisplay::outputScale(
    void* data,
    wl_output* output,
    int32_t factor
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    self->scale = factor;
}

void WaylandDisplay::outputName(
    void* data,
    wl_output* output,
    const char* name
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    self->name = name ? name : "";
}

void WaylandDisplay::outputDescription(
    void* data,
    wl_output* output,
    const char* description
){
    auto* self = static_cast<Output*>(data);
    if(!self) return;

    self->description = description ? description : "";
}


const wl_output_listener WaylandDisplay::outputListener = {
    WaylandDisplay::outputGeometry,
    WaylandDisplay::outputMode,
    WaylandDisplay::outputDone,
    WaylandDisplay::outputScale,
    WaylandDisplay::outputName,
    WaylandDisplay::outputDescription
};

bool WaylandDisplay::bindGlobals(){
    const GlobalInfo* compositor = findFirstGlobal("wl_compositor");
    const GlobalInfo* layer_shell = findFirstGlobal("zwlr_layer_shell_v1");
    std::vector<const GlobalInfo*> monitors = findEveryGlobal("wl_output");

    if(!compositor || !layer_shell || monitors.empty()){
        if(!compositor){ std::cerr << "Cannot find interface wl_compositor.\n";  }
        if(!layer_shell){ std::cerr << "Cannot find interface zwlr_layer_shell_v1.\n";  }
        if(monitors.empty()){ std::cerr << "Cannot find any interface wl_output.\n";  }
        
        return false;
    }

    uint32_t compositor_ver = std::min(static_cast<uint32_t>(wl_compositor_interface.version), compositor->version);
    uint32_t layer_shell_ver = std::min(static_cast<uint32_t>(zwlr_layer_shell_v1_interface.version), layer_shell->version);

    this->compositor 
        = static_cast<wl_compositor*>(wl_registry_bind(registry, compositor->name, &wl_compositor_interface, compositor_ver));

    this->layerShell 
        = static_cast<zwlr_layer_shell_v1*>(wl_registry_bind(registry, layer_shell->name, &zwlr_layer_shell_v1_interface, layer_shell_ver));

    for(const GlobalInfo* outInfo : monitors){

        uint32_t output_ver = std::min(
            static_cast<uint32_t>(wl_output_interface.version),
            outInfo->version
        );

        wl_output* boundOutput =
            static_cast<wl_output*>(
                wl_registry_bind(
                    registry,
                    outInfo->name,
                    &wl_output_interface,
                    output_ver
                )
            );

        if(!boundOutput){
            std::cerr << "Failed to bind wl_output "
                    << outInfo->name << '\n';
            continue;
        }

        auto output = std::make_unique<Output>();

        output->registryName = outInfo->name;
        output->version = output_ver;
        output->proxy = boundOutput;

        if(wl_output_add_listener(
            boundOutput,
            &outputListener,
            output.get()
        ) < 0){

            std::cerr << "Failed to register output listener for "
                    << outInfo->name << '\n';

            wl_output_destroy(boundOutput);
            continue;
        }

        outputs.push_back(std::move(output));
    }

    if(!this->compositor || !this->layerShell || this->outputs.empty()){
        if(!this->compositor){ std::cerr << "Cannot bind interface wl_compositor.\n";  }
        if(!this->layerShell){ std::cerr << "Cannot bind interface zwlr_layer_shell_v1.\n";  }
        if(this->outputs.empty()){ std::cerr << "Cannot bind any interface wl_output.\n";  }
        
        unbindGlobals();
        return false;
    }


    if(wl_display_roundtrip(display) < 0){
        std::cerr << "Failed to receive initial output information.\n";
        unbindGlobals();
        return false;
    }

    for(const auto& output : outputs){
        std::cout << "Monitor: " << output->name << '\n';
        std::cout << "Resolution: "
                << output->width << "x" << output->height << '\n';

        std::cout << "Refresh Rate: "
                << output->refreshRate / 1000.0 << " Hz\n";

        std::cout << "Scale: " << output->scale << '\n';
    }

    return true;
}

bool WaylandDisplay::init(){
    display = wl_display_connect(nullptr);
    if(!display){
        std::cerr << "Wayland display is null.\n";
        return false;
    } else {
        registry = wl_display_get_registry(display);
        if(!registry){
            std::cerr << "Failed to create wayland registry.\n"; 
            terminate();
            return false;
        }
        
        if(wl_registry_add_listener(registry, &registrylistener, this) < 0){
            std::cerr << "Failed to register Wayland registry listener.\n";
            terminate();
            return false;
        }
        if (wl_display_roundtrip(display) < 0) {
            std::cerr << "Wayland roundtrip failed.\n";
            terminate();
            return false;
        }
    }

    return true;
}

void WaylandDisplay::unbindGlobals(){
    if(this->layerShell){
        zwlr_layer_shell_v1_destroy(this->layerShell);
        this->layerShell = nullptr;
    }

    for(auto& out : outputs){
        if(out->proxy){
            wl_output_destroy(out->proxy);
            out->proxy = nullptr;
        }
    }

    outputs.clear();

    if(this->compositor){
        wl_compositor_destroy(this->compositor);
        this->compositor = nullptr;
    }
}

void WaylandDisplay::terminate(){
    unbindGlobals();

    if(registry){
        wl_registry_destroy(registry);
        registry = nullptr;
    }

    if(display){
        wl_display_disconnect(display);
        display = nullptr;
    }
}

const WaylandDisplay::GlobalInfo* WaylandDisplay::findFirstGlobal(const std::string& interface){
    for(auto it = globals.begin(); it != globals.end(); ++it){
        if(it->interface == interface){
            return &(*it);
        }
        
    }

    return nullptr;
}

std::vector<const WaylandDisplay::GlobalInfo*> WaylandDisplay::findEveryGlobal(const std::string& interface){
    std::vector<const GlobalInfo*> found;
    for(auto it = globals.begin(); it != globals.end(); ++it){
        if(it->interface == interface){
            found.push_back(&(*it));
        }
    }

    return found;
}


wl_compositor* WaylandDisplay::getCompositor() const {
    return compositor;
}
zwlr_layer_shell_v1* WaylandDisplay::getLayerShell() const {
    return layerShell;
}

const std::vector<std::unique_ptr<Output>>& WaylandDisplay::getOutputs() const {
    return outputs;
}

wl_display* WaylandDisplay::getDisplay() const {
    return display;
}

bool WaylandDisplay::roundtrip(){
    if(!display) return false;

    return wl_display_roundtrip(display) >= 0;
}

int WaylandDisplay::dispatch(){
    if(!display) return -1;

    return wl_display_dispatch(display);
}

int WaylandDisplay::dispatchPending(){
    if(!display) return -1;

    return wl_display_dispatch_pending(display);
}