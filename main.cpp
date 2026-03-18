#include <SDL3/SDL.h>
#include <vector>
#include <random>
#include <cmath>

const int WIDTH = 1000;
const int HEIGHT = 800;
const int PARTICLE_COUNT = 1500;
const int COLORS_COUNT = 4;

struct Particle {
    float x, y;
    float vx, vy;
    int color;
};

// This matrix defines how colors interact
// Positive = Attraction, Negative = Repulsion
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

void ApplyForce(Particle& p1, const Particle& p2, float delta) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;

    // Calculate distance squared for performance
    float d2 = dx * dx + dy * dy;
    float r = 80.0f; // Interaction radius

    if (d2 > 0 && d2 < r * r) {
        float d = std::sqrt(d2);
        float force = 0;

        // The Force Curve:
        // 1. If very close, strong repulsion (prevents overlapping)
        // 2. Otherwise, use the interaction matrix
        if (d < 20.0f) {
            force = (d / 20.0f) - 1.0f;
        }
        else {
            float strength = interactionMatrix[p1.color][p2.color];
            force = strength * (1.0f - std::abs(2.0f * d - r - 20.0f) / (r - 20.0f));
        }

        p1.vx += (dx / d) * force * 50.0f * delta;
        p1.vy += (dy / d) * force * 50.0f * delta;
    }
}

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Particle Life: Digital Biome", WIDTH, HEIGHT, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    std::vector<Particle> particles;
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> posX(0, WIDTH);
    std::uniform_real_distribution<float> posY(0, HEIGHT);
    std::uniform_int_distribution<int> col(0, COLORS_COUNT - 1);

    for (int i = 0; i < PARTICLE_COUNT; i++) {
        particles.push_back({ posX(rng), posY(rng), 0, 0, col(rng) });
    }

    RandomizeRules();

    bool running = true;
    SDL_Event event;
    Uint64 lastTime = SDL_GetTicksNS();

    // Color Palette for the 4 species
    SDL_Color palette[4] = {
        {255, 50, 50, 255},   // Red
        {50, 255, 50, 255},   // Green
        {50, 100, 255, 255},  // Blue
        {255, 255, 100, 255}  // Yellow
    };

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN) RandomizeRules(); // Press any key to mutate the biome!
        }

        Uint64 currentTime = SDL_GetTicksNS();
        float dt = (float)(currentTime - lastTime) / 1000000000.0f;
        lastTime = currentTime;

        // --- Physics Update ---
        for (auto& p1 : particles) {
            for (const auto& p2 : particles) {
                ApplyForce(p1, p2, dt);
            }

            // Friction/Damping (prevents infinite acceleration)
            p1.vx *= 0.85f;
            p1.vy *= 0.85f;

            p1.x += p1.vx;
            p1.y += p1.vy;

            // Soft boundaries (wrap around like Torus)
            if (p1.x < 0) p1.x = WIDTH; if (p1.x > WIDTH) p1.x = 0;
            if (p1.y < 0) p1.y = HEIGHT; if (p1.y > HEIGHT) p1.y = 0;
        }

        // --- Render ---
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        for (const auto& p : particles) {
            SDL_SetRenderDrawColor(renderer, palette[p.color].r, palette[p.color].g, palette[p.color].b, 255);
            SDL_RenderPoint(renderer, p.x, p.y);
        }
        SDL_RenderPresent(renderer);
    }

    SDL_Quit();
    return 0;
}