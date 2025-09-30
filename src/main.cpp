// Main: sets up world, systems and a simple loop. ImGui integration is optional (USE_IMGUI).
#include <iostream>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <memory> 

#include "ecs.h"
#include "genome.h"
#include "nn.h"
#include "db.h"
#include "systems.h"

#ifdef USE_SDL
#include <SDL.h>
#endif

#ifdef USE_IMGUI
// user must provide ImGui + backend (e.g., SDL2 + OpenGL)
#include "imgui.h"
#include "imgui_impl_sdl.h"
#include "imgui_impl_opengl3.h"
#endif

int main(int argc, char** argv) {
    // Certifique-se de que a macro PROJECT_VERSION está definida, caso contrário remova esta linha
    // std::cout << "Cynggets - skeleton v" << PROJECT_VERSION << "\n";
    std::cout << "Cynggets - skeleton\n";

    ecs::World world;

    // optional DB
#ifdef USE_SQLITE
    DB db;
    if (!db.open("cynggets.db")) {
        std::cerr << "Warning: could not open DB\n";
    } else {
        db.initSchema();
    }
#endif

    // spawn some food entities
    systems::spawnRandomFood(world, 50, 800.0f, 600.0f);

    // spawn some cynggets
    for (int i=0;i<20;++i) {
        auto e = world.create();
        Genome g = Genome::example();
        // small variation seed
        g.mutate(0.01f);
        world.addComponent<ecs::CompGenome>(e, g);
        world.addComponent<ecs::CompEnergy>(e, 100.0f);
        // Passando argumentos diretamente, sem as chaves {}
        world.addComponent<ecs::CompPosition>(e, (float)(rand()%800), (float)(rand()%600));
        world.addComponent<ecs::CompVelocity>(e, 0.0f, 0.0f);
    }

    // create NN caches for all entities with genome
    world.each<ecs::CompGenome>([&](ecs::Entity id, ecs::CompGenome &cg){
        // Usando std::make_unique para inicializar o ponteiro inteligente
        cg.nn = std::make_unique<NN>(NN::fromGenome(cg.g));
    });

#ifdef USE_SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    SDL_Window* win = SDL_CreateWindow("Cynggets - skeleton", 100,100,800,600, SDL_WINDOW_SHOWN);
    if (!win) { std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl; SDL_Quit(); return 1; }

    // CRIAÇÃO DO RENDERER: essencial para desenhar
    // Usamos ACCELERATED para performance e PRESENTVSYNC para V-sync (limita a 60 FPS)
    SDL_Renderer* renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer Error: " << SDL_GetError() << std::endl; 
        SDL_DestroyWindow(win); SDL_Quit(); return 1; 
    }
    
    bool running = true;
    SDL_Event eevt;
    const int TARGET_MS = 16; // 16ms ~= 60 FPS
    
    while (running) {
        while (SDL_PollEvent(&eevt)) {
            if (eevt.type == SDL_QUIT) running = false;
        }

        // ------------------------------------
        // LÓGICA / SIMULAÇÃO
        // ------------------------------------
        systems::sensingSystem(world);
        systems::neuralSystem(world);
        systems::movementSystem(world, 1.0f/60.0f);
        systems::metabolismSystem(world, 1.0f/60.0f);
        systems::feedingSystem(world);
        systems::spawnFoodTick(world, 1.0f/60.0f, 0.2f, 800.0f, 600.0f);

        // ------------------------------------
        // RENDERIZAÇÃO
        // ------------------------------------
        
        // 1. Limpar a tela (fundo preto)
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // 2. Desenhar os elementos do ECS
        
        // Desenha Comida (Verde)
        SDL_SetRenderDrawColor(renderer, 0, 200, 0, 255);
        world.each<ecs::CompEnergy, ecs::CompPosition>([&](ecs::Entity fe, ecs::CompEnergy &feE, ecs::CompPosition &feP){
            // Verifica se não tem CompGenome (é comida, não Cyngget)
            if (!world.hasComponent<ecs::CompGenome>(fe)) { 
                // A posição (x, y) é o canto superior esquerdo do quadrado
                SDL_Rect r = {(int)feP.x, (int)feP.y, 4, 4}; 
                SDL_RenderFillRect(renderer, &r);
            }
        });

        // Desenha Cynggets (Branco)
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        world.each<ecs::CompGenome, ecs::CompPosition>([&](ecs::Entity id, ecs::CompGenome &cg, ecs::CompPosition &pos){
            SDL_Rect r = {(int)pos.x, (int)pos.y, 8, 8}; 
            SDL_RenderFillRect(renderer, &r);
        });

        // 3. Apresentar o desenho na tela (troca o buffer)
        SDL_RenderPresent(renderer);

        // SDL_Delay(TARGET_MS); // Não é mais estritamente necessário se usar VSYNC, mas pode ser útil
    }

    // LIMPEZA
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
#else
    // Headless loop for testing
    for (int t=0;t<600;++t) {
        systems::sensingSystem(world);
        systems::neuralSystem(world);
        systems::movementSystem(world, 1.0f/60.0f);
        systems::metabolismSystem(world, 1.0f/60.0f);
        systems::feedingSystem(world);
        systems::spawnFoodTick(world, 1.0f/60.0f, 0.05f, 800.0f, 600.0f);
    }
    std::cout << "Headless run complete\n";
#endif

    std::cout << "Exiting.\n";
    return 0;
}