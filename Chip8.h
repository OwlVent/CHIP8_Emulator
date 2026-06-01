#pragma once

#include <cstdint>
#include <vector>
#include <string>

class Chip8{
    public:
        Chip8();
        bool LoadROM(const std::string& filename);
        void Cycle();

        uint32_t video[64*32]{};

    private:
        uint8_t memory[4096];
        uint8_t registers[16]{};
        uint16_t index{};
        uint16_t pc{};
        uint16_t stack[16]{};
        uint8_t sp{};
        uint8_t delayTimer{};
        uint8_t soundTimer{};
        uint16_t opcode{};
        uint8_t keypad[16]{};
};