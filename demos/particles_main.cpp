//#define SUNDER_SINGLE_THREADED
#include "particles_def.hpp"


void add_particle(Scene& scene) {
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

namespace particles {

template<typename Scene>
int move(Scene& scene) {
    scene
        .manager()
        .template for_entities<Move>(
            nullptr,
            [&](Entity& entity) {
                auto [pos, vel] = sunder::get<Pos, Velocity>(entity);
                double dt = scene.timer().delta();
                pos.x += vel.x * dt;
                pos.y += vel.y * dt;
            });

    return 0;
}

template<typename Scene>
int accel(Scene& scene) {
    scene
        .manager()
        .template for_entities<Accelerate>(
            nullptr,
            [&](Entity& entity) {
                auto [vel, accel] = sunder::get<Velocity, Accel>(entity);
                double dt = scene.timer().delta();
                vel.x += accel.x * dt;
                vel.y += accel.y * dt;
            });

    return 0;
}

template<typename Scene>
int damage(Scene& scene) {
    scene
        .manager()
        .template for_entities<Damage>(
            nullptr,
            [&](Entity& entity) {
                auto [life] = sunder::get<Life>(entity);
                life.life -= scene.timer().delta();

                if (life.life < 0.0) {
                    entity.destroy();
                    add_particle(scene);
                }
            });
    return 0;
}

template<typename Scene>
int fade(Scene& scene) {
    scene
        .manager()
        .template for_entities<Fade>(
            nullptr,
            [&](Entity& entity) {
                const auto [life] = sunder::get<Life>(entity);
                auto [size] = sunder::get<Size>(entity);
                size.size = life.life * 4.0;
            });
    return 0;
}

template<typename Scene>
int draw(Scene& scene) {
    const auto& render = RenderSystem::get();
    render.set_color(0x00, 0x00, 0x00);
    render.clear();

    scene
        .manager()
        .template for_entities<Draw>(
            nullptr,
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

} // namespace particles

int sdl_quit(Scene&) {
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            return 1;
        }
    }
    return 0;
}

int print_fps(Scene& scene) {
    printf("\rFPS: %f", scene.timer().fps());
    return 0;
}

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    RenderSystem::get().startup();

    Scene scene = Scene();

    scene.frame_start<sdl_quit>();
    scene.frame_end<print_fps>();

    for (size_t i = 0; i < NUM_PARTICLES; ++i) {
        add_particle(scene);
    }

    scene.run();

    printf("\n");
    RenderSystem::get().shutdown();
}
