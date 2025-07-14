#pragma once

#include "move.hpp"
#include "move_generation.hpp"
#include <array>
#include <cstdint>
#include <vector>
#include <string>
#include <sstream>
#include <cctype>

class Board
{

    private:
        std::array<uint64_t, 12> bitboards;
        int epSquare;
        bool canCastleShortWhite_;
        bool canCastleLongWhite_;
        bool canCastleShortBlack_;
        bool canCastleLongBlack_;
        bool whiteTurn;

    public:
        Board();
        Board(const Board& other);
        Board(std::string fen);
        int pieceToBitboardIdx(char c);
        bool operator==(const Board& other) const;
        void legalMoves(std::vector<Move>& moves);
        void checkLegalMoves(std::vector<Move>& moves);
        bool checkCastleLegality(bool isShortCastle) const;
        bool inCheck() const;
        bool inMate();
        bool inStalemate();
        bool isInsufficientMaterial() const;
        bool isGameOver();
        int findKing(bool whiteKing) const;
        void makeMove(const Move& move);
        void castle(int afterCastleKingIdx, int beforeCastleRookIdx, int afterCastleRookIdx);
        void enPassant(int sqFrom, int enPassantSquare);
        void promote(int from, int to, int promoPiece);
        int pieceAt(int sq) const;
        void updateCastlingRights(const Move& move, int pieceType);
        std::array<uint64_t, 12> getBitboards() const;
        int enPassantSquare() const;
        bool turn() const;
        uint64_t allPieces() const;
        uint64_t oppPieces() const;
        uint64_t ownPieces() const;
        bool canCastleShortWhite() const;
        bool canCastleLongWhite() const;
        bool canCastleShortBlack() const;
        bool canCastleLongBlack() const;

};