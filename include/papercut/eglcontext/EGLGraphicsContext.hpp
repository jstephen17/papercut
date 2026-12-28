
#pragma once

#include <wayland-client.h>
#include <wayland-egl.h>

#include <EGL/egl.h>
#include <glad/glad.h>

class EGLGraphicsContext {

    public:
        EGLGraphicsContext() = default;
        ~EGLGraphicsContext();

        EGLGraphicsContext(const EGLGraphicsContext&) = delete;
        EGLGraphicsContext& operator=(const EGLGraphicsContext&) = delete;

        bool init(
            wl_display* display,
            wl_surface* surface,
            int width,
            int height
        );

        void terminate();

        bool makeCurrent();
        bool swapBuffers();

        void resize(int width, int height);

        bool isInitialized() const;

        EGLDisplay getDisplay() const;
        EGLSurface getSurface() const;

    private:
        wl_display* waylandDisplay = nullptr;
        wl_surface* waylandSurface = nullptr;

        wl_egl_window* eglWindow = nullptr;

        EGLDisplay eglDisplay = EGL_NO_DISPLAY;
        EGLConfig eglConfig = nullptr;
        EGLContext eglContext = EGL_NO_CONTEXT;
        EGLSurface eglSurface = EGL_NO_SURFACE;

        EGLint major, minor, configCount;

        int width = 0;
        int height = 0;

        bool eglInitialized = false;
        bool initialized = false;

        void showEGLError();
};
