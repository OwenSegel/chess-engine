#include <iostream>
#include <array>
#include <cstdint>
#include <vector>
#include "interface_helper.hpp"
#include "move.hpp"
#include "board.hpp"

static std::array<std::string, 12> unicodePieces =
{
    "♟", "♞", "♝", "♜", "♛", "♚",   // white
    "♙", "♘", "♗", "♖", "♕", "♔"  // black
};

static std::array<std::string, 8> fileLetters =
{
    "a", "b", "c", "d", "e", "f", "g", "h"
};

static std::string getPieceAt(const std::array<uint64_t, 12>& bitboards, int sq)
{
    for (int i = 0; i < 12; i++) if (bitboards[i] & (1ULL << sq)) return unicodePieces[i];
    return " ";
};

void printBoard(const std::array<uint64_t, 12>& bitboards)
{

    std::cout << "     a   b   c   d   e   f   g   h\n";
    std::cout << "   +---+---+---+---+---+---+---+---+\n";
    for (int rank = 7; rank >= 0; rank--){
        std::cout << " " << rank + 1 << " ";
        for (int file = 0; file < 8; file++){
            int sq = rank * 8 + file;
            std::cout << "| " << getPieceAt(bitboards, sq) << " ";
        }
        std::cout << "| " << rank + 1 << "\n   +---+---+---+---+---+---+---+---+\n";
    }
    std::cout << "     a   b   c   d   e   f   g   h\n\n";

}

void printBitboard(uint64_t bitboard)
{

    std::cout << "     a   b   c   d   e   f   g   h\n";
    std::cout << "   +---+---+---+---+---+---+---+---+\n";
    for (int rank = 7; rank >= 0; rank--){
        std::cout << " " << rank + 1 << " ";
        for (int file = 0; file < 8; file++){
            int sq = rank * 8 + file;
            std::cout << "| " << ((bitboard & (1ULL << sq)) ? "1" : " ") << " ";
        }
        std::cout << "| " << rank + 1 << "\n   +---+---+---+---+---+---+---+---+\n";
    }
    std::cout << "     a   b   c   d   e   f   g   h\n\n";

}

void printMove(const Move& move, int pieceIdx, bool isCapture)
{
    if (move.isShortCastle()) std::cout << "O-O";
    else if (move.isLongCastle()) std::cout << "O-O-O";
    else std::cout << unicodePieces[pieceIdx] << (isCapture ? "x" : "") << fileLetters[move.to()%8] << move.to()/8+1;
    if (move.isPromotion()) std::cout << "=" + unicodePieces[move.promotionPiece()];
}

void printMoveList(const std::vector<Move>& moves, Board& board)
{
    std::cout << moves.size() << " Moves:\n";
    for (int i = 0; i < moves.size(); i++){
        std::cout << (i+1) << ": ";
        printMove(moves[i], board.pieceAt(moves[i].from()), moves[i].isEnPassant() || board.pieceAt(moves[i].to()) != -1);
        std::cout << "\n";
    }
}

void printUpdate(const Move& move, const Board& board)
{

    std::cout << "---------------------------------------\n\n";

    std::cout << (!board.turn() ? "White's Move: " : "Black's Move: ");
    // no way to know if was a capture (if undo implemented then you can)
    printMove(move, board.pieceAt(move.to()), false);
    std::cout << "\n";
    printBoard(board.getBitboards());

}