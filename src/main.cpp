#include <papercut/converter/ASCIIConverter.hpp>
#include <papercut/converter/ConversionSettings.hpp>
#include <papercut/converter/ImageData.hpp>
#include <papercut/platform/wayland/WaylandBackend.hpp>
#include <papercut/renderer/BackgroundColor.hpp>
#include <papercut/renderer/Font.hpp>

#include <cerrno>
#include <csignal>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sstream>

#include <cstring>
#include <poll.h>
#include <sys/signalfd.h>
#include <unistd.h>
#include <wayland-client.h>

namespace {
volatile std::sig_atomic_t keepRunning = 1;

std::string DEFAULT_FONT_PATH = "assets/fonts/JetBrainsMonoNerdFont-Medium.ttf";
unsigned int DEFAULT_FONT_SIZE = 18;

void handleSignal(int) {
    keepRunning = 0;
}

void printUsage(std::ostream& out) {
    out <<
        "Papercut - lightweight Wayland ASCII wallpaper engine\n\n"
        "Usage:\n"
        "  papercut set <image-path> [options]\n"
        "  papercut --help\n"
        "  papercut set --help\n\n"
        "Options:\n"
        "  --columns <number>       ASCII output width (default: 180)\n"
        "  --charset <name>         basic, extended, or custom (default: extended)\n"
        "  --custom-chars <chars>   Character ramp for custom charset\n"
        "  --brightness <number>    Brightness adjustment: -1.0 to 1.0\n"
        "  --contrast <number>      Contrast adjustment: 0.1 to 3.0\n"
        "  --threshold <number>     Enable threshold: 0.0 to 1.0\n"
        "  --preprocessing          Enable Chafa preprocessing\n"
        "  --darktodense            Enable darker pixels to use denser characters\n"
        "  --monochrome             Display monochrome ascii\n"
        "  --color                  Display colored ascii (default)\n"
        "  --background <hex>       Background color (default: #000000)\n"
        "  -h, --help               Show this help\n";
}

bool readValue(
    int& index,
    int argc,
    char* argv[],
    const std::string& option,
    std::string& value
) {
    if (index + 1 >= argc) {
        std::cerr << "Missing value for " << option << ".\n";
        return false;
    }

    value = argv[++index];
    return true;
}

bool parseFloat(
    const std::string& value,
    float& destination,
    const std::string& option
) {
    try {
        size_t consumed = 0;
        float parsed = std::stof(value, &consumed);
        if (consumed != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        destination = parsed;
        return true;
    } catch (const std::exception&) {
        std::cerr << "Invalid number for " << option << ": " << value << '\n';
        return false;
    }
}

bool parseInt(
    const std::string& value,
    int& destination,
    const std::string& option
) {
    try {
        size_t consumed = 0;
        int parsed = std::stoi(value, &consumed);
        if (consumed != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        destination = parsed;
        return true;
    } catch (const std::exception&) {
        std::cerr << "Invalid integer for " << option << ": " << value << '\n';
        return false;
    }
}

bool parseHexColor(
    const std::string& input,
    BackgroundColor& color
) {
    std::string hex = input;

    if (!hex.empty() && hex.front() == '#') {
        hex.erase(hex.begin());
    }

    if (hex.size() != 6) {
        return false;
    }

    unsigned int value = 0;

    std::stringstream stream;
    stream << std::hex << hex;

    if (!(stream >> value) || !stream.eof()) {
        return false;
    }

    color.r = static_cast<float>((value >> 16) & 0xFF) / 255.0f;
    color.g = static_cast<float>((value >> 8) & 0xFF) / 255.0f;
    color.b = static_cast<float>(value & 0xFF) / 255.0f;

    return true;
}


bool parseSetCommand(
    int argc,
    char* argv[],
    std::string& imagePath,
    ConversionSettings& settings,
    BackgroundColor& backgroundColor
) {
    if (argc < 3 || std::string(argv[2]) == "--help" ||
        std::string(argv[2]) == "-h") {
        printUsage(std::cout);
        return false;
    }

    imagePath = argv[2];

    for (int i = 3; i < argc; ++i) {
        const std::string option = argv[i];
        std::string value;

        if (option == "--color") {
            settings.colorEnabled = true;
        } else if (option == "--monochrome") {
            settings.colorEnabled = false;
        } else if (option == "--darktodense") {
            settings.darkToDense = true;
        }else if (option == "--preprocessing") {
            settings.preprocessingEnabled = true;
        } else if (option == "--columns") {
            if (!readValue(i, argc, argv, option, value) ||
                !parseInt(value, settings.columns, option)) {
                return false;
            }
        } else if (option == "--charset") {
            if (!readValue(i, argc, argv, option, value)) {
                return false;
            }

            if (value == "basic") {
                settings.characterSet = CharacterSet::Basic;
            } else if (value == "extended") {
                settings.characterSet = CharacterSet::Extended;
            } else if (value == "custom") {
                settings.characterSet = CharacterSet::Custom;
            } else {
                std::cerr << "Unknown character set: " << value << '\n';
                return false;
            }
        } else if (option == "--custom-chars") {
            if (!readValue(i, argc, argv, option, value)) {
                return false;
            }
            settings.customCharacters = value;
            settings.characterSet = CharacterSet::Custom;
        } else if (option == "--brightness") {
            if (!readValue(i, argc, argv, option, value) ||
                !parseFloat(value, settings.brightness, option)) {
                return false;
            }
        } else if (option == "--contrast") {
            if (!readValue(i, argc, argv, option, value) ||
                !parseFloat(value, settings.contrast, option)) {
                return false;
            }
        } else if (option == "--threshold") {
            if (!readValue(i, argc, argv, option, value) ||
                !parseFloat(value, settings.brightnessThreshold, option)) {
                return false;
            }
            settings.thresholdEnabled = true;
        }else if (option == "--background") {
            if (!readValue(i, argc, argv, option, value)) {
                return false;
            }

            if (!parseHexColor(value, backgroundColor)) {
                std::cerr << "Invalid background color. Use #RRGGBB.\n";
                return false;
            }
        } else if (option == "--help" || option == "-h") {
            printUsage(std::cout);
            return false;
        } else {
            std::cerr << "Unknown option: " << option << '\n';
            return false;
        }
    }

    if (settings.characterSet == CharacterSet::Custom &&
        settings.customCharacters.empty()) {
        std::cerr << "The custom character set requires --custom-chars.\n";
        return false;
    }

    return true;
}

bool runWaylandEventLoop(
    WaylandBackend& backend,
    int signalFd
) {
    wl_display* display = backend.getDisplay();

    if (!display) {
        std::cerr << "Invalid Wayland display.\n";
        return false;
    }

    const int waylandFd = wl_display_get_fd(display);

    while (backend.isReady()) {

        // Prepare to read. If events are already pending,
        // dispatch them before preparing another read.
        while (wl_display_prepare_read(display) != 0) {
            if (wl_display_dispatch_pending(display) < 0) {
                std::cerr << "Failed to dispatch pending Wayland events.\n";
                return false;
            }

            if (!backend.isReady()) {
                return true;
            }
        }

        // Flush outgoing Wayland requests.
        bool needsWrite = false;

        if (wl_display_flush(display) < 0) {
            if (errno == EAGAIN) {
                needsWrite = true;
            } else {
                wl_display_cancel_read(display);
                std::cerr << "Failed to flush Wayland requests.\n";
                return false;
            }
        }

        pollfd descriptors[2]{};

        descriptors[0].fd = waylandFd;
        descriptors[0].events = POLLIN;

        if (needsWrite) {
            descriptors[0].events |= POLLOUT;
        }

        descriptors[1].fd = signalFd;
        descriptors[1].events = POLLIN;

        // Sleep until Wayland sends an event or a signal arrives.
        const int result = poll(descriptors, 2, -1);

        if (result < 0) {
            wl_display_cancel_read(display);

            if (errno == EINTR) {
                continue;
            }

            std::cerr << "Poll failed: " << std::strerror(errno) << '\n';
            return false;
        }

        // Handle shutdown first.
        if (descriptors[1].revents & POLLIN) {
            signalfd_siginfo signalInfo{};

            wl_display_cancel_read(display);

            const ssize_t bytes = read(
                signalFd,
                &signalInfo,
                sizeof(signalInfo)
            );

            if (bytes != sizeof(signalInfo)) {
                std::cerr << "Failed to read shutdown signal.\n";
                return false;
            }

            std::cout << "\nShutdown signal received.\n";
            return true;
        }

        // Check for a broken Wayland connection.
        if (descriptors[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            wl_display_cancel_read(display);
            std::cerr << "Wayland connection lost.\n";
            return false;
        }

        // Read incoming events if available.
        if (descriptors[0].revents & POLLIN) {
            if (wl_display_read_events(display) < 0) {
                std::cerr << "Failed to read Wayland events.\n";
                return false;
            }

            if (wl_display_dispatch_pending(display) < 0) {
                std::cerr << "Failed to dispatch Wayland events.\n";
                return false;
            }
        } else {
            // No readable events. Cancel the prepared read before
            // attempting another flush on the next iteration.
            wl_display_cancel_read(display);
        }
    }

    return true;
}

int runSet(
    const std::string& imagePath,
    const ConversionSettings& settings,
    BackgroundColor backgroundColor
) {
    ImageData image;
    if (!image.loadFromFile(imagePath)) {
        return 1;
    }

    ASCIIConverter converter;
    if (!converter.convert(image, settings)) {
        return 1;
    }

    std::cout
        << "Converted " << imagePath << " to "
        << converter.getColumns() << " x " << converter.getRows()
        << " ASCII characters.\n"
        << "Starting Wayland wallpaper...\n";

    
    // Block shutdown signals so they can be received through signalfd.
    sigset_t signalMask;
    sigset_t previousMask;

    sigemptyset(&signalMask);
    sigaddset(&signalMask, SIGINT);
    sigaddset(&signalMask, SIGTERM);

    if (sigprocmask(SIG_BLOCK, &signalMask, &previousMask) < 0) {
        std::cerr << "Failed to block shutdown signals.\n";
        return 1;
    }

    const int signalFd = signalfd(
        -1,
        &signalMask,
        SFD_CLOEXEC | SFD_NONBLOCK
    );

    if (signalFd < 0) {
        std::cerr << "Failed to create signal descriptor: "
                  << std::strerror(errno) << '\n';

        sigprocmask(SIG_SETMASK, &previousMask, nullptr);
        return 1;
    }

    WaylandBackend backend;

    if (!backend.init(
            converter.getLines(), 
            converter.getColors(), 
            settings.colorEnabled, 
            settings.fontpath, 
            settings.fontsize,
            backgroundColor)) 
    {
        close(signalFd);
        sigprocmask(SIG_SETMASK, &previousMask, nullptr);
        return 1;
    }

    std::cout << "Papercut is running. Press Ctrl+C to exit.\n";

    const bool success = runWaylandEventLoop(backend, signalFd);

    // All graphics cleanup happens outside the signal handling mechanism.
    backend.terminate();

    close(signalFd);

    // Restore the signal mask after cleanup.
    sigprocmask(SIG_SETMASK, &previousMask, nullptr);

    std::cout << "Papercut stopped.\n";

    return success ? 0 : 1;
}
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(std::cerr);
        return 1;
    }

    const std::string command = argv[1];

    if (command == "--help" || command == "-h") {
        printUsage(std::cout);
        return 0;
    }

    if (command == "set" && argc >= 3 &&
        (std::string(argv[2]) == "--help" || std::string(argv[2]) == "-h")) {
        printUsage(std::cout);
        return 0;
    }

    if (command != "set") {
        std::cerr << "Unknown command: " << command << "\n\n";
        printUsage(std::cerr);
        return 1;
    }

    std::string imagePath;
    ConversionSettings settings;
    BackgroundColor backgroundColor;

    settings.fontpath = DEFAULT_FONT_PATH;
    settings.fontsize = DEFAULT_FONT_SIZE;

    if (!parseSetCommand(argc, argv, imagePath, settings, backgroundColor)) {
        return 1;
    }

    float characterAspectRatio = 0.0f;

    if (!Font::measureCharacterAspectRatio(
            settings.fontpath,
            settings.fontsize,
            characterAspectRatio)) {
        std::cerr << "Failed to measure font metrics.\n";
        return 1;
    }

    settings.characterAspectRatio = characterAspectRatio;

    return runSet(imagePath, settings, backgroundColor);
}
