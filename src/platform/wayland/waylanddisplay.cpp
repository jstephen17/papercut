#include <papercut/platform/wayland/WaylandDisplay.hpp>
#include <iostream>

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

void WaylandDisplay::terminate(){
    if(registry){
        wl_registry_destroy(registry);
        registry = nullptr;
    }

    if(display){
        wl_display_disconnect(display);
        display = nullptr;
    }
}

const WaylandDisplay::GlobalInfo* WaylandDisplay::findGlobal(const std::string& interface){
    for(auto it = globals.begin(); it != globals.end(); ++it){
        if(it->interface == interface){
            return &(*it);
        }
    }

    return nullptr;
}
