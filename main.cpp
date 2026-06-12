#include <iostream>
#include <chrono>
#include <thread>

#include "Chip8.h"
#include <SDL3/SDL.h>

int main(int argc, char** argv) {
    // 1. Проверяем, передал ли пользователь путь к игре (ROM)
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <ROM File>" << std::endl;
        return 1;
    }

    // 2. Инициализируем наш эмулятор
    Chip8 chip8;

    // 3. Загружаем ROM
    if (!chip8.LoadROM(argv[1])) {
        std::cerr << "Error: Could not load ROM file!" << std::endl;
        return 1;
    }

    std::cout << "ROM loaded successfully. Starting emulation..." << std::endl;

    if (!SDL_Init(SDL_INIT_VIDEO)){
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    } else {printf("SDL Initialized successfully!\n");}

    const int SCALE = 15;
    const int WIDTH = 64 * SCALE;
    const int HEIGHT = 32 * SCALE;

    SDL_Window* window = SDL_CreateWindow("CHIP-8 Emulator", WIDTH, HEIGHT, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    // 4. Главный цикл эмуляции (Emulation Loop)
    // В будущем здесь будет окно SDL, а пока просто "мотор"
    bool quit = false;
    SDL_Event e;

    while (!quit) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) quit = true;
        }
        
        // Выполняем один такт процессора
        chip8.Cycle();

        // --- Отрисовка ---
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Черный фон
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // Белые пиксели
        
        for (int i = 0; i < 64 * 32; ++i) {
            if (chip8.video[i] > 0) {
                int x = i % 64;
                int y = i / 64;
                SDL_FRect rect = { (float)x * SCALE, (float)y * SCALE, (float)SCALE, (float)SCALE };
                SDL_RenderFillRect(renderer, &rect);
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(1); // Чтобы не нагружать процессор на 100%
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}