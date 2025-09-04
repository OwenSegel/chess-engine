#pragma once

#include <cstdint>

struct Undo
{
    int8_t capturedPiece = -1;
    int8_t epSquare = -1;
    uint8_t castlingRights = 0;
    uint8_t halfMoveClock;
};