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

    SDL_FPoint xytoab(float x, float y, SDL_FPoint rar={-2.5, 1}, SDL_FPoint iar={-1.1, 1.1}) {
        return {
            rar.x + x/conf::logical_size.x * (rar.y-rar.x),
            iar.y - y/conf::logical_size.y * (iar.y-iar.x)
        };
    } 
}

class FractalRenderer {
    private:
        SDL_Renderer *&renderer;
        PixelRenderer pixel_renderer;
        SDL_Texture *fractal_texture = nullptr;

    public:
        FractalRenderer(SDL_Renderer *&renderer, SDL_Point resolution) : renderer(renderer), pixel_renderer(renderer) {
            this->fractal_texture = SDL_CreateTexture(
                renderer,
                SDL_PIXELFORMAT_RGBA128_FLOAT,
                SDL_TEXTUREACCESS_TARGET,
                resolution.x,
                resolution.y
            );
        }

        ~FractalRenderer() {
            SDL_DestroyTexture(this->fractal_texture);
            this->fractal_texture = nullptr;
        }

        void draw(int max_iterations, SDL_FPoint rar={-2.5, 1}, SDL_FPoint iar={-1.1, 1.1}) {
            SDL_SetRenderTarget(this->renderer, this->fractal_texture);
            for (int y{0}; y < conf::logical_size.y; ++y) {
                for (int x{0}; x < conf::logical_size.x; ++x) {
                    SDL_FPoint z = {0, 0}, c = Mandelbrot::xytoab(x, y, rar, iar);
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
            SDL_FRect dstrect = {0, 0, (float)this->fractal_texture->w, (float)this->fractal_texture->h};
            SDL_RenderTexture(this->renderer, this->fractal_texture, nullptr, &dstrect);
        }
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

    FractalRenderer fractal_renderer(renderer, {conf::logical_size.x, conf::logical_size.y});
    fractal_renderer.draw(128);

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
            }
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
