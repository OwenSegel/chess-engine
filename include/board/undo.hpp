#pragma once

struct Undo
{
    int capturedPiece = -1;
    int epSquare = -1;
    bool canCastleShortWhite;
    bool canCastleLongWhite;
    bool canCastleShortBlack;
    bool canCastleLongBlack;
    // int halfMoveClock;
};