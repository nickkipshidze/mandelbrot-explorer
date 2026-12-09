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
    
    public:
        SDL_FPoint real_axes_range = {-2.5, 1};
        SDL_FPoint imaginary_axes_range = {-1.1, 1.1};

        FractalRenderer(SDL_Renderer *&renderer) : renderer(renderer), pixel_renderer(renderer) {}

        ~FractalRenderer() {
            if (this->fractal_texture) {
                SDL_DestroyTexture(this->fractal_texture);
                this->fractal_texture = nullptr; 
            }
        }

        void create(SDL_Point resolution, SDL_FPoint range_offset, float scale, int max_iterations) {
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

            SDL_FPoint rar = {
                this->real_axes_range.x*scale+range_offset.x,
                this->real_axes_range.y*scale+range_offset.x
            };
            SDL_FPoint iar = {
                this->imaginary_axes_range.x*scale+range_offset.y,
                this->imaginary_axes_range.y*scale+range_offset.y
            };

            SDL_SetRenderTarget(this->renderer, this->fractal_texture);
            SDL_SetRenderDrawColor(this->renderer, 0, 0, 0, 255);
            SDL_RenderClear(this->renderer);

            for (int y{0}; y < resolution.y; ++y) {
                for (int x{0}; x < resolution.x; ++x) {
                    SDL_FPoint z = {0, 0}, c = Mandelbrot::xytoab(x, y, rar, iar, resolution);
                    int iteration;
                    for (iteration = 0; iteration < max_iterations; ++iteration) {
                        z = Mandelbrot::z_next(z, c);
                        if (z.x*z.x + z.y*z.y > 4)
                            break;
                    }
                    if (z.x*z.x + z.y*z.y > 4) {
                        Uint8 color_value = (Uint8)((float)iteration/max_iterations*255.0f);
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
    SDL_FPoint offset = {0, 0};
    float pan_speed = 0.005f;
    float scale = 1.0f;
    bool quick_render = false;
    bool update = true;
};

// Started dev 12:10 AM
// Paused dev 3:10 AM
// Continued dev 03:46 PM
// Paused dev 4:46 PM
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
                        viewport.offset.x -= event.motion.xrel * viewport.pan_speed * viewport.scale;
                        viewport.offset.y += event.motion.yrel * viewport.pan_speed * viewport.scale;
                        viewport.update = true;
                        viewport.quick_render = true;
                    }
                    break;
                case SDL_EVENT_MOUSE_WHEEL:
                    SDL_FPoint mouse;
                    SDL_GetMouseState(&mouse.x, &mouse.y);
                    SDL_RenderCoordinatesFromWindow(renderer, mouse.x, mouse.y, &mouse.x, &mouse.y);

                    SDL_FPoint before = Mandelbrot::xytoab(
                        mouse.x, mouse.y, {
                            fractal_renderer.real_axes_range.x*viewport.scale+viewport.offset.x,
                            fractal_renderer.real_axes_range.y*viewport.scale+viewport.offset.x
                        }, {
                            fractal_renderer.imaginary_axes_range.x*viewport.scale+viewport.offset.y,
                            fractal_renderer.imaginary_axes_range.y*viewport.scale+viewport.offset.y
                        }
                    );

                    viewport.scale = viewport.scale * SDL_pow(1.1f, event.wheel.y*2.0f);

                    SDL_FPoint after = Mandelbrot::xytoab(
                        mouse.x, mouse.y, {
                            fractal_renderer.real_axes_range.x*viewport.scale+viewport.offset.x,
                            fractal_renderer.real_axes_range.y*viewport.scale+viewport.offset.x
                        }, {
                            fractal_renderer.imaginary_axes_range.x*viewport.scale+viewport.offset.y,
                            fractal_renderer.imaginary_axes_range.y*viewport.scale+viewport.offset.y
                        }
                    );

                    viewport.offset = {
                        viewport.offset.x + before.x - after.x,
                        viewport.offset.y + before.y - after.y
                    };
                    
                    viewport.update = true;
                    viewport.quick_render = true;
                    
                    break;
            }
        }

        int max_iterations = 64 + (int)(32.0f * SDL_log10(1.0f / viewport.scale));

        if (viewport.update && viewport.quick_render) {
            fractal_renderer.create({conf::logical_size.x/10, conf::logical_size.y/10}, viewport.offset, viewport.scale, max_iterations);
            viewport.quick_render = false;
        } else if (viewport.update && !viewport.quick_render) {
            viewport.update = false;
            SDL_Log("* Rendering in high resolution...");
            fractal_renderer.create(conf::logical_size, viewport.offset, viewport.scale, max_iterations);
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
