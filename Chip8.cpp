#include "Chip8.h"
#include <cstring>

#include <fstream>

const unsigned int START_ADDRESS = 0x200;
const unsigned int FONTSET_SIZE = 80;

const unsigned char fontset[FONTSET_SIZE] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0,		// 0
	0x20, 0x60, 0x20, 0x20, 0x70,		// 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0,		// 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0,		// 3
	0x90, 0x90, 0xF0, 0x10, 0x10,		// 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0,		// 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0,		// 6
	0xF0, 0x10, 0x20, 0x40, 0x40,		// 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0,		// 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0,		// 9
	0xF0, 0x90, 0xF0, 0x90, 0x90,		// A
	0xE0, 0x90, 0xE0, 0x90, 0xE0,		// B
	0xF0, 0x80, 0x80, 0x80, 0xF0,		// C
	0xE0, 0x90, 0x90, 0x90, 0xE0,		// D
	0xF0, 0x80, 0xF0, 0x80, 0xF0,		// E
	0xF0, 0x80, 0xF0, 0x80, 0x80		// F
};

const unsigned int FONSET_START_ADDRESS = 0x50;

Chip8::Chip8(){
    pc = START_ADDRESS;

    for (unsigned int i = 0; i < FONTSET_SIZE; ++i){
        memory[FONSET_START_ADDRESS + i] = fontset[i];
    }
}

bool Chip8::LoadROM(const std::string& filename){
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if (file.is_open()){
        std::streampos size = file.tellg();
        char* buffer = new char[size];

        file.seekg(0, std::ios::beg);
        file.read(buffer, size);
        file.close();

        for (long i = 0; i < size; i++){
            memory[START_ADDRESS + i] = static_cast<uint8_t>(buffer[i]);
        }

        delete[] buffer;
        return true;
    }
    return false;
}

void Chip8::Cycle() {
    // --- 1. FETCH (Выборка) ---
    // Нам нужно прочитать 2 байта и склеить их в один 16-битный opcode.
    // Пример: memory[pc] = 0xA2, memory[pc+1] = 0xF0.
    // (0xA2 << 8) становится 0xA200. 
    // 0xA200 | 0xF0 становится 0xA2F0.
    opcode = (memory[pc] << 8) | memory[pc + 1];

    // Сразу двигаем PC на следующую команду. 
    // Так как команда заняла 2 байта, прибавляем 2.
    pc += 2;

    // --- 2. DECODE & EXECUTE (Декодирование и выполнение) ---
    // Мы смотрим на первую "тетраду" (nibble) — первые 4 бита опкода.
    // Для этого используем побитовое И (&) с маской 0xF000.
    switch (opcode & 0xF000) {
        // Команда 1NNN: Jump (Переход)
        // Пример: 0x1250 -> перейти по адресу 0x250
        case 0x1000:
            pc = opcode & 0xFFF; // Извлекаем адрес NNN и записываем в PC
            break;
        // Команда 6XNN: Set (Запись в регистр)
        // Пример: 0x61FF -> записать число 0xFF в регистр V1    
        case 0x6000:{
            uint8_t x = (opcode & 0x0F00) >> 8; // Извлекаем X (номер регистра)
            uint8_t nn = (opcode & 0x00FF); // Извлекаем число NN
            registers[x] = nn;
            break;
        }
        // Команда 7XNN: Add (Сложение без переноса)
        // Пример: 0x7205 -> прибавить 5 к значению в регистре V2
        case 0x7000:{
            uint8_t x = (opcode & 0x0F00) >> 8;
            uint8_t nn = (opcode & 0x00FF);
            registers[x] += nn;
            break;
        }
        case 0xA000:
            index = opcode & 0x0FFF;
            break;

        case 0x0000:{
            switch (opcode & 0x00FF) {
                case 0x00E0: // Команда 00E0 - Очистка экрана
                    memset(video, 0, sizeof(video)); // Заполняем массив экрана нулями
                    break;
                case 0x00EE: // Команда 00EE - Возврат из подпрограммы
                    --sp;
                    pc = stack[sp];
                    break;  
            }
            break;
        }
        case 0xD000:{
            uint8_t x = registers[(opcode & 0x0F00) >> 8] % 64;
            uint8_t y = registers[(opcode & 0x00F0) >> 4] % 32;
            uint8_t height = opcode & 0x000F;

            registers[0xF] = 0;

            for (unsigned int row = 0; row < height; row++) {
                unsigned int currentY = (y + row) % 32;
                uint8_t spriteByte = memory[index + row];
                for (unsigned int col = 0; col < 8; col++){
                    unsigned int currentX = (x + col) % 64;
                    uint8_t spritePixel = spriteByte & (0x80 >> col);

                    uint32_t* screenPixel = &video[currentY * 64 + currentX];
                    if (spritePixel) {
                        if (*screenPixel == 0xFFFFFFFF){
                            registers[0xF] = 1;
                        }
                        *screenPixel ^= 0xFFFFFFFF;
                    } 
                }
            }
            break;
        }
        default:
            printf("Unknow opcode: [0x%04X]\n", opcode);
            break;
    }

    // --- 3. Таймеры ---
    // Они должны тикать с частотой 60 Гц. Пока упростим:
    if (delayTimer > 0) --delayTimer;
    if (soundTimer > 0) --soundTimer;
}