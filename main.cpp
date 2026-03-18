#include <SDL3/SDL.h>
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>

// Global dimensions that update on resize
int windowWidth = 1000;
int windowHeight = 800;
const int PARTICLE_COUNT = 1500;
const int COLORS_COUNT = 4;
const float PADDING = 50.0f; // The "No-Go" zone at the edges

struct Particle {
    float x, y;
    float vx, vy;
    int color;
};

float interactionMatrix[COLORS_COUNT][COLORS_COUNT];

void RandomizeRules() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int i = 0; i < COLORS_COUNT; i++) {
        for (int j = 0; j < COLORS_COUNT; j++) {
            interactionMatrix[i][j] = dist(rng);
        }
    }
}

void ApplyForces(Particle& p1, const std::vector<Particle>& particles, float delta) {
    // 1. Particle-to-Particle Interactions
    for (const auto& p2 : particles) {
        if (&p1 == &p2) continue;

        float dx = p2.x - p1.x;
        float dy = p2.y - p1.y;
        float d2 = dx * dx + dy * dy;
        float r = 80.0f; 

        if (d2 > 0 && d2 < r * r) {
            float d = std::sqrt(d2);
            float force = 0;
            
            if (d < 20.0f) {
                force = (d / 20.0f) - 1.0f; // Strong repulsion if too close
            } else {
                float strength = interactionMatrix[p1.color][p2.color];
                force = strength * (1.0f - std::abs(2.0f * d - r - 20.0f) / (r - 20.0f));
            }

            p1.vx += (dx / d) * force * 40.0f * delta;
            p1.vy += (dy / d) * force * 40.0f * delta;
        }
    }

    // 2. Boundary Avoidance (The Padding Logic)
    float steerStrength = 100.0f * delta;
    if (p1.x < PADDING) p1.vx += steerStrength;
    if (p1.x > windowWidth - PADDING) p1.vx -= steerStrength;
    if (p1.y < PADDING) p1.vy += steerStrength;
    if (p1.y > windowHeight - PADDING) p1.vy -= steerStrength;

    // Hard clamp to ensure they never actually leave the window
    p1.x = std::clamp(p1.x, 0.0f, (float)windowWidth);
    p1.y = std::clamp(p1.y, 0.0f, (float)windowHeight);
}

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    // Added SDL_WINDOW_RESIZABLE flag
    SDL_Window* window = SDL_CreateWindow("Digital Biome: Resizeable", windowWidth, windowHeight, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    std::vector<Particle> particles;
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> posX(PADDING, windowWidth - PADDING);
    std::uniform_real_distribution<float> posY(PADDING, windowHeight - PADDING);
    std::uniform_int_distribution<int> col(0, COLORS_COUNT - 1);

    for (int i = 0; i < PARTICLE_COUNT; i++) {
        particles.push_back({ posX(rng), posY(rng), 0, 0, col(rng) });
    }

    RandomizeRules();

    bool running = true;
    SDL_Event event;
    Uint64 lastTime = SDL_GetTicksNS();

    SDL_Color palette[4] = {
        {255, 80, 80, 255}, {80, 255, 80, 255}, {80, 150, 255, 255}, {255, 255, 100, 255}
    };

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) running = false;
            
            // Catching the Resize Event
            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                windowWidth = event.window.data1;
                windowHeight = event.window.data2;
                SDL_Log("Window Resized to: %d x %d", windowWidth, windowHeight);
            }

            if (event.type == SDL_EVENT_KEYDOWN) RandomizeRules();
        }

        Uint64 currentTime = SDL_GetTicksNS();
        float dt = (float)(currentTime - lastTime) / 1000000000.0f;
        lastTime = currentTime;
        if (dt > 0.1f) dt = 0.1f;

        // Update Physics
        for (auto& p : particles) {
            ApplyForces(p, particles, dt);
            
            p.vx *= 0.90f; // Friction
            p.vy *= 0.90f;
            p.x += p.vx;
            p.y += p.vy;
        }

        // Render
        SDL_SetRenderDrawColor(renderer, 5, 5, 10, 255);
        SDL_RenderClear(renderer);

        // Optional: Draw the "Petri Dish" boundary (uncomment to see the pad)
        // SDL_SetRenderDrawColor(renderer, 20, 20, 30, 255);
        // SDL_FRect marginRect = {PADDING, PADDING, windowWidth - PADDING*2, windowHeight - PADDING*2};
        // SDL_RenderRect(renderer, &marginRect);

        for (const auto& p : particles) {
            SDL_SetRenderDrawColor(renderer, palette[p.color].r, palette[p.color].g, palette[p.color].b, 255);
            SDL_RenderPoint(renderer, p.x, p.y);
        }
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}