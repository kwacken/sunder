#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>

#include "util/sdl.hpp"

//#define SUNDER_SINGLE_THREADED
#include <sunder.hpp>

#define System(SCENE)                           \
    template<typename scene_t>                  \
    int exec(scene_t& SCENE)

#define NUM_PARTICLES 5000

struct Pos { double x, y; };
struct Velocity { double x, y; };
struct Accel { double x, y; };
struct Size { double size; };
struct Color { uint8_t red, green, blue; };
struct Life { double life; };

template<typename scene_t>
void add_particle(scene_t& scene) {
    double vx_dir = (std::rand() % 2 == 0) ? 1.0 : -1.0;
    double vy_dir = (std::rand() % 2 == 0) ? 1.0 : -1.0;
    double ax_dir = (std::rand() % 2 == 0) ? 1.0 : -1.0;
    double ay_dir = (std::rand() % 2 == 0) ? 1.0 : -1.0;

    scene
        .manager()
        .create_entity()
        .add(
            Pos {
                (std::rand() % 1000) + 140.0,
                (std::rand() % 700) + 50.0
            },
            Velocity {
                vx_dir * (std::rand() % 200),
                vy_dir * (std::rand() % 200)
            },
            Accel {
                ax_dir * (std::rand() % 50),
                ay_dir * (std::rand() % 50)
            },
            Color { 0xFF, 0x00, 0x00 },
            Size { 16.0 },
            Life { (std::rand() % 1000) * 0.004 }
            );
}

template<typename into_t, typename from_t, typename... depends_t>
struct DeltaMove {
    sunder_require(sunder::Read<from_t>(),
                   sunder::Write<into_t>(),
                   sunder::Depend<depends_t...>(),
                   sunder::Tags<>());

    System(scene) {
        scene
            .manager()
            .for_entities(
                this,
                [&](auto& entity) {
                    auto [into, from] = sunder::get<into_t, from_t>(entity);
                    double dt = scene.timer().delta();
                    into.x += from.x * dt;
                    into.y += from.y * dt;
                });
        return 0;
    }
};

struct Damage {
    sunder_require(sunder::Read<>(),
                   sunder::Write<Life>(),
                   sunder::Depend<>(),
                   sunder::Tags<>());

    System(scene) {
        scene
            .manager()
            .for_entities(
                this,
                [&](auto& entity) {
                    auto [life] = sunder::get<Life>(entity);
                    life.life -= scene.timer().delta();

                    if (life.life < 0.0) {
                        entity.destroy();
                        add_particle(scene);
                    }
                });
        return 0;
    }
};

struct Fade {
    sunder_require(sunder::Read<Life>(),
                   sunder::Write<Size>(),
                   sunder::Depend<Damage>(),
                   sunder::Tags<>());

    System(scene) {
        scene
            .manager()
            .for_entities(
                this,
                [&](auto& entity) {
                    const auto [life] = sunder::get<Life>(entity);
                    auto [size] = sunder::get<Size>(entity);
                    size.size = life.life * 4.0;
                });
        return 0;
    }
};


struct Draw {
    sunder_require(sunder::Read<Pos, Size, Color>(),
                   sunder::Write<>(),
                   sunder::Depend<
                   Fade,
                   DeltaMove<Pos, Velocity, DeltaMove<Velocity, Accel>>>(),
                   sunder::Tags<>());

    System(scene) {
        const auto& render = RenderSystem::get();
        render.set_color(0x00, 0x00, 0x00);
        render.clear();

        scene
            .manager()
            .for_entities(
                this,
                [&](auto& entity) {
                    const auto [pos, size, color]
                        = sunder::get<Pos, Size, Color>(entity);

                    render.set_color(color.red, color.green, color.blue);
                    SDL_Rect rect = {
                        static_cast<int>(pos.x),
                        static_cast<int>(pos.y),
                        static_cast<int>(size.size),
                        static_cast<int>(size.size)
                    };
                    SDL_RenderFillRect(render.renderer, &rect);
                });

        render.present();
        return 0;
    }
};

template<typename scene_t>
int sdl_quit(scene_t&) {
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            return 1;
        }
    }
    return 0;
}

template<typename scene_t>
int print_fps(scene_t& scene) {
    printf("\rFPS: %f", scene.timer().fps());
    return 0;
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    RenderSystem::get().startup();

    auto scene =
        sunder::Scene(
            sunder::Components<
            Pos, Velocity, Accel, Size, Color, Life>(),
            sunder::Systems<
            DeltaMove<Velocity, Accel>,
            DeltaMove<Pos, Velocity, DeltaMove<Velocity, Accel>>,
            Fade,
            Damage,
            Draw>(),
            sunder::Tags<>());

    scene.frame_start<sdl_quit>();
    scene.frame_end<print_fps>();

    for (size_t i = 0; i < NUM_PARTICLES; ++i) {
        add_particle(scene);
    }

    scene.run();

    printf("\n");
    RenderSystem::get().shutdown();
}
