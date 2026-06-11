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

    // 4. Главный цикл эмуляции (Emulation Loop)
    // В будущем здесь будет окно SDL, а пока просто "мотор"
    bool quit = false;
    while (!quit) {
        // Выполняем один такт процессора
        chip8.Cycle();

        // Тут будет отрисовка видео, если флаг отрисовки поднят
        // if (chip8.drawFlag) { ... render ... }

        // Маленькая пауза, чтобы эмулятор не "летел" слишком быстро
        // В идеале Chip-8 работает на частоте около 500-700 Гц
        std::this_thread::sleep_for(std::chrono::microseconds(1200));
        
        // Для теста: прервем цикл через какое-то время, 
        // пока у нас нет обработки нажатия кнопок
        // quit = true; 
    }

    return 0;
}