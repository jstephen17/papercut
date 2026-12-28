#include <papercut/eglcontext/EGLGraphicsContext.hpp>

#include <EGL/egl.h>
#include <iostream>

EGLGraphicsContext::~EGLGraphicsContext(){
    terminate();
}

bool EGLGraphicsContext::init(
    wl_display* display,
    wl_surface* surface,
    int width,
    int height
){
    if(!display || !surface){
        if(!display) std::cerr << "Failed to initialize EGLGraphicsContext, wl_display is null.\n";
        if(!surface) std::cerr << "Failed to initialize EGLGraphicsContext, wl_surface is null.\n";
        
        return false;
    }

    waylandDisplay = display;
    waylandSurface = surface;
    this->width = width;
    this->height = height;

    eglWindow = wl_egl_window_create(surface, width, height);

    if(!eglWindow){
        std::cerr << "Failed to initialize EGLGraphicsContext, cannot create a wl_egl_window.\n";
        terminate();
        return false;
    }
    
    eglDisplay = eglGetDisplay(static_cast<EGLNativeDisplayType>(display));

    if(eglDisplay == EGL_NO_DISPLAY){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglGetDisplay returned EGL_NO_DISPLAY.\n";
        terminate();
        return false;
    }

    if(!eglInitialize(eglDisplay, &major, &minor)){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglInitialize was unsuccessful.\n";
        terminate();
        return false;
    }

    eglInitialized = false;

    EGLint configAttrib[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };

    if(!eglChooseConfig(eglDisplay, configAttrib, &eglConfig, 1, &configCount)){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglChooseConfig was unsuccessful.\n";
        terminate();
        return false;
    }

    if(configCount <= 0){
        std::cerr << "Failed to initialize EGLGraphicsContext, eglChooseConfig was unsuccessful.\n";
        terminate();
        return false;
    }

    if(!eglBindAPI(EGL_OPENGL_API)){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglBindAPI was unsuccessful.\n";
        terminate();
        return false;
    }

    EGLint contextAttrib[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,
        EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };

    eglContext = eglCreateContext(eglDisplay, eglConfig, EGL_NO_CONTEXT, contextAttrib);

    if(eglContext == EGL_NO_CONTEXT){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglCreateContext returned EGL_NO_CONTEXT.\n";
        terminate();
        return false;
    }

    eglSurface = eglCreateWindowSurface(eglDisplay, eglConfig, eglWindow, nullptr);

    if(eglSurface == EGL_NO_SURFACE){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglCreateWindowSurface returned EGL_NO_SURFACE.\n";
        terminate();
        return false;
    }

    if(!eglMakeCurrent(eglDisplay, eglSurface, eglSurface, eglContext)){
        showEGLError();

        std::cerr << "Failed to initialize EGLGraphicsContext, eglMakeCurrent was unsuccessful.\n";
        terminate();
        return false;
    }   

    if(gladLoadGLLoader((GLADloadproc)eglGetProcAddress) != 1){
        std::cerr << "Failed to initialize EGLGraphicsContext, gladLoadGLLoader was unsuccessful.\n";
        terminate();
        return false;
    }

    initialized = true;
    return true;
}


void EGLGraphicsContext::terminate(){
    initialized = false;

    if(eglDisplay != EGL_NO_DISPLAY && eglInitialized){
        eglMakeCurrent(
            eglDisplay,
            EGL_NO_SURFACE,
            EGL_NO_SURFACE,
            EGL_NO_CONTEXT
        );
    }

    if(eglSurface != EGL_NO_SURFACE){
        eglDestroySurface(eglDisplay, eglSurface);
        eglSurface = EGL_NO_SURFACE;
    }

    if(eglContext != EGL_NO_CONTEXT){
        eglDestroyContext(eglDisplay, eglContext);
        eglContext = EGL_NO_CONTEXT;
    }

    if(eglDisplay != EGL_NO_DISPLAY){
        if(eglInitialized){
            eglTerminate(eglDisplay);
            eglInitialized = false;
        }

        eglDisplay = EGL_NO_DISPLAY;
    }

    if(eglWindow){
        wl_egl_window_destroy(eglWindow);
        eglWindow = nullptr;
    }

    eglConfig = nullptr;
    configCount = 0;
    major = 0;
    minor = 0;

    width = 0;
    height = 0;

    waylandDisplay = nullptr;
    waylandSurface = nullptr;
}

bool EGLGraphicsContext::makeCurrent(){
    if(!initialized || eglDisplay == EGL_NO_DISPLAY || eglContext == EGL_NO_CONTEXT || eglSurface == EGL_NO_SURFACE){
        std::cerr << "EGLGraphicsContext failed, cannot call eglMakeCurrent, it is not initialized.\n";
        return false;
    }

    if(!eglMakeCurrent(eglDisplay, eglSurface, eglSurface, eglContext)){
        showEGLError();
        std::cerr << "EGLGraphicsContext failed, eglMakeCurrent was unsuccessful.\n";
        return false;
    }
    return true;   
}

bool EGLGraphicsContext::swapBuffers(){
    if(!initialized || eglDisplay == EGL_NO_DISPLAY || eglSurface == EGL_NO_SURFACE){
        std::cerr << "EGLGraphicsContext failed, cannot call eglSwapBuffers, it is not initialized.\n";
        return false;
    }
    if(!eglSwapBuffers(eglDisplay, eglSurface)){
        showEGLError();
        std::cerr << "EGLGraphicsContext failed, eglSwapBuffers was unsuccessful.\n";
        return false;
    }
    return true;   
}

void EGLGraphicsContext::resize(int width, int height){
    if(!eglWindow || !initialized){
        std::cerr << "Cannot resize EGLGraphicsContext, must be initialized first.\n";
        return;
    }

    if(width <= 0 || height <= 0){
        std::cerr << "Cannot resize EGLGraphicsContext, size contains zero or negative values.\n";
        return;
    }

    this->width = width;
    this->height = height;

    wl_egl_window_resize(eglWindow, width, height, 0, 0);
}

bool EGLGraphicsContext::isInitialized() const {
    return initialized;
}

EGLDisplay EGLGraphicsContext::getDisplay() const {
    return eglDisplay;
}

EGLSurface EGLGraphicsContext::getSurface() const{
    return eglSurface;
}

void EGLGraphicsContext::showEGLError(){
    EGLint error = eglGetError();
    std::cerr << "EGL error: 0x" << std::hex << error << std::dec << '\n';
}