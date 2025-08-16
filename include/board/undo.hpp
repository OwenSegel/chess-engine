#pragma once

#include <cstdint>

struct Undo
{
    int capturedPiece = -1;
    int epSquare = -1;
    uint32_t castlingRights = 0;
    // int halfMoveClock;
};