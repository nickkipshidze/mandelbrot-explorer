#include <SDL3/SDL.h>

#include "conf.hpp"

class PixelRenderer {
    private:
        SDL_Renderer *&renderer;
    
    public:
        PixelRenderer(SDL_Renderer *&renderer) : renderer(renderer) {}

        void render(SDL_Point position, SDL_Color color) {
            SDL_SetRenderDrawColor(this->renderer, color.r, color.g, color.b, color.a);
            SDL_RenderPoint(this->renderer, position.x, position.y);
        }
};

namespace Mandelbrot {
    SDL_FPoint z_next(SDL_FPoint z, SDL_FPoint c) {
        return {z.x*z.x - z.y*z.y + c.x, 2*z.x*z.y + c.y};
    }

    SDL_FPoint xytoab(float x, float y, SDL_FPoint rar={-2.5, 1}, SDL_FPoint iar={-1.1, 1.1}, SDL_Point size=conf::logical_size) {
        return {
            rar.x + x/size.x * (rar.y-rar.x),
            iar.y - y/size.y * (iar.y-iar.x)
        };
    } 
}

class FractalRenderer {
    private:
        SDL_Renderer *&renderer;
        PixelRenderer pixel_renderer;
        SDL_Texture *fractal_texture = nullptr;

        SDL_FPoint real_axes_range = {-2.5, 1};
        SDL_FPoint imaginary_axes_range = {-1.1, 1.1};
    
    public:
        float scale = 1.0f;
        int max_iterations = 32;
        SDL_FPoint range_offset = {0, 0};
        SDL_Point resolution = {0, 0};

        FractalRenderer(SDL_Renderer *&renderer) : renderer(renderer), pixel_renderer(renderer) {}

        ~FractalRenderer() {
            if (this->fractal_texture) {
                SDL_DestroyTexture(this->fractal_texture);
                this->fractal_texture = nullptr; 
            }
        }

        void set_scale(float scale) {
            if (scale == this->scale) return;
            this->scale = scale;
            this->draw();
        }

        void set_max_iterations(int max_iterations) {
            if (max_iterations == this->max_iterations) return;
            this->max_iterations = max_iterations;
            this->draw();
        }

        void set_range_offset(SDL_FPoint range_offset) {
            if (range_offset.x == this->range_offset.x && range_offset.y == this->range_offset.y) return;
            this->range_offset = range_offset;
            this->draw();
        }

        void set_resolution(SDL_Point resolution) {
            if (resolution.x == this->resolution.x && resolution.y == this->resolution.y) return;
            this->resolution = resolution;
            this->draw();
        }

        SDL_FPoint xytoab(float x, float y) {
            SDL_FPoint rar = {
                this->real_axes_range.x*this->scale+this->range_offset.x,
                this->real_axes_range.y*this->scale+this->range_offset.x
            };
            SDL_FPoint iar = {
                this->imaginary_axes_range.x*this->scale+this->range_offset.y,
                this->imaginary_axes_range.y*this->scale+this->range_offset.y
            };

            return Mandelbrot::xytoab(x, y, rar, iar, this->resolution);
        }

        void draw() {
            if (this->fractal_texture) {
                SDL_DestroyTexture(this->fractal_texture);
                this->fractal_texture = nullptr; 
            }

            this->fractal_texture = SDL_CreateTexture(
                renderer,
                SDL_PIXELFORMAT_RGBA128_FLOAT,
                SDL_TEXTUREACCESS_TARGET,
                resolution.x,
                resolution.y
            );

            SDL_SetRenderTarget(this->renderer, this->fractal_texture);
            SDL_SetRenderDrawColor(this->renderer, 0, 0, 0, 255);
            SDL_RenderClear(this->renderer);

            for (int y{0}; y < resolution.y; ++y) {
                for (int x{0}; x < resolution.x; ++x) {
                    SDL_FPoint z = {0, 0}, c = this->xytoab(x, y);
                    int iteration;
                    for (iteration = 0; iteration < this->max_iterations; ++iteration) {
                        z = Mandelbrot::z_next(z, c);
                        if (z.x*z.x + z.y*z.y > 4)
                            break;
                    }
                    if (z.x*z.x + z.y*z.y > 4) {
                        Uint8 color_value = (Uint8)((float)iteration/this->max_iterations*255.0f);
                        this->pixel_renderer.render({x, y}, {color_value, color_value, color_value, 255});
                    }
                }
            }

            SDL_SetRenderTarget(this->renderer, nullptr);
        }

        void render() {
            SDL_FRect dstrect = {0, 0, (float)conf::logical_size.x, (float)conf::logical_size.y};
            SDL_RenderTexture(this->renderer, this->fractal_texture, nullptr, &dstrect);
        }
};

struct Viewport {
    SDL_FPoint current = {0, 0};
    SDL_FPoint target = {0, 0};
    float scale = 1.0f;
    float pan_speed = 0.005f;
};

// Started dev 12:10 AM
int main(int, char *[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return -1;
    }

    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(
        conf::title,
        conf::window_size.x,
        conf::window_size.y,
        0,
        &window,
        &renderer
    )) {
        SDL_Log("Failed to create window & renderer: %s", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    SDL_SetRenderLogicalPresentation(renderer, conf::logical_size.x, conf::logical_size.y, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderVSync(renderer, 1);

    FractalRenderer fractal_renderer(renderer);
    fractal_renderer.set_resolution({conf::logical_size.x, conf::logical_size.y});
    fractal_renderer.draw();
    Viewport viewport;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                        running = false;
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (event.motion.state & SDL_BUTTON_LMASK) {
                        viewport.target.x += event.motion.xrel * viewport.pan_speed;
                        viewport.target.y += event.motion.yrel * viewport.pan_speed;
                    }
                    break;
                case SDL_EVENT_MOUSE_WHEEL:
                    fractal_renderer.set_resolution({conf::logical_size.x/10, conf::logical_size.y/10});

                    SDL_FPoint mouse;
                    SDL_GetMouseState(&mouse.x, &mouse.y);
                    SDL_RenderCoordinatesFromWindow(renderer, mouse.x, mouse.y, &mouse.x, &mouse.y);

                    SDL_FPoint before = fractal_renderer.xytoab(mouse.x, mouse.y);
                    float new_scale = viewport.scale * SDL_pow(1.1f, event.wheel.y);

                    fractal_renderer.scale = new_scale;
                    SDL_FPoint after = fractal_renderer.xytoab(mouse.x, mouse.y);

                    SDL_FPoint new_offset = {
                        fractal_renderer.range_offset.x + before.x - after.x,
                        fractal_renderer.range_offset.y + before.y - after.y
                    };
                    
                    viewport.scale = new_scale;
                    viewport.current = {new_offset.x, new_offset.y};
                    viewport.target = viewport.current;
                    fractal_renderer.set_range_offset({-viewport.current.x, viewport.current.y});
                    // fractal_renderer.set_range_offset(new_offset);

                    break;
            }
        }

        SDL_FPoint delta_viewport = {
            viewport.target.x - viewport.current.x,
            viewport.target.y - viewport.current.y
        };
        viewport.current.x += delta_viewport.x;
        viewport.current.y += delta_viewport.y;

        SDL_MouseButtonFlags mouse_button_flags = SDL_GetMouseState(nullptr, nullptr);
        if (mouse_button_flags & SDL_BUTTON_LEFT || delta_viewport.x*delta_viewport.x > 0.000001 || delta_viewport.y*delta_viewport.y > 0.000001) {
            fractal_renderer.set_resolution({conf::logical_size.x/10, conf::logical_size.y/10});
            fractal_renderer.set_range_offset({-viewport.current.x, viewport.current.y});
        } else {
            fractal_renderer.set_resolution({conf::logical_size.x, conf::logical_size.y});
        }
        
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        fractal_renderer.render();
        
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
