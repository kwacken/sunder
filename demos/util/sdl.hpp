#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>

class RenderSystem {
public:
    static constexpr int WIDTH = 1280;
    static constexpr int HEIGHT = 800;

    static RenderSystem& get() {
        static RenderSystem instance;
        return instance;
    }

    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const RenderSystem&) = delete;

    void startup(const char* title = "Sunder") {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) {
            fail("SDL_Init");
        }

        window = SDL_CreateWindow(title,
                                  SDL_WINDOWPOS_CENTERED,
                                  SDL_WINDOWPOS_CENTERED,
                                  WIDTH, HEIGHT,
                                  SDL_WINDOW_SHOWN);
        if (!window) {
            fail("SDL_CreateWindow");
        }

        renderer = SDL_CreateRenderer(window, -1, 0);
        if (!renderer) {
            fail("SDL_CreateRenderer");
        }

        release_context();
    }

    void shutdown() {
        if (renderer) {
            SDL_DestroyRenderer(renderer);
            renderer = nullptr;
        }
        if (window) {
            SDL_DestroyWindow(window);
            window = nullptr;
        }
        SDL_Quit();
    }

    void set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFF) const {
        SDL_SetRenderDrawColor(renderer, r, g, b, a);
    }

    void clear() const { SDL_RenderClear(renderer); }
    void present() const {
        SDL_RenderPresent(renderer);
        // The next frame may draw from a different worker thread.
        release_context();
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

private:
    RenderSystem() = default;

    void release_context() const {
        if (SDL_GL_GetCurrentContext()) {
            SDL_GL_MakeCurrent(window, nullptr);
        }
    }

    [[noreturn]] static void fail(const char* what) {
        fprintf(stderr, "%s failed: %s\n", what, SDL_GetError());
        exit(1);
    }
};
