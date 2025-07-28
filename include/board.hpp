#pragma once

#include "move.hpp"
#include "move_generation.hpp"
#include "undo.hpp"
#include "interface_helper.hpp"
#include <array>
#include <cstdint>
#include <vector>
#include <sstream>

class Board
{

    private:
        std::array<uint64_t, 12> bitboards;
        std::array<int, 64> pieceAtSquare;
        int ply;
        int epSquare;
        bool canCastleShortWhite_;
        bool canCastleLongWhite_;
        bool canCastleShortBlack_;
        bool canCastleLongBlack_;
        bool whiteTurn;

    public:
        Board();
        void initPieceAtSquare();
        Board(std::string fen);
        int pieceToBitboardIdx(char c);
        std::string generateFen() const;
        void legalMoves(std::vector<Move>& moves);
        void checkLegalMoves(std::vector<Move>& moves);
        bool checkCastleLegality(bool isShortCastle) const;
        bool isCheck(const Move& move);
        bool isCapture(const Move& move);
        bool inCheck(bool turn) const;
        bool inMate(bool turn);
        bool inStalemate(bool turn);
        bool isInsufficientMaterial() const;
        bool isGameOver();
        int findKing(bool whiteKing) const;
        bool isEndgame() const;
        void nullMove();
        void createUndo(Undo& undo);
        int makeMove(const Move& move);
        void castle(int afterCastleKingIdx, int beforeCastleRookIdx, int afterCastleRookIdx);
        void enPassant(int sqFrom, int enPassantSquare);
        int promote(int from, int to, int promoPiece);
        void unmakeMove(const Move& move, const Undo& undo);
        void uncastle(int kingFrom, int kingTo, int rookFrom, int rookTo);
        void unEnPassant(int from, int to);
        void unpromote(int from, int to, int promoPieceType, int capturedPiece);
        int pieceAt(int sq) const;
        void updateCastlingRights(const Move& move, int pieceType, int capturedPieceIdx, int to);
        const std::array<uint64_t, 12>& getBitboards() const;
        int enPassantSquare() const;
        bool turn() const;
        uint64_t allPieces() const;
        uint64_t oppPieces() const;
        uint64_t ownPieces() const;
        int countPieces() const;
        int getPly() const;
        bool canCastleShortWhite() const;
        bool canCastleLongWhite() const;
        bool canCastleShortBlack() const;
        bool canCastleLongBlack() const;
        int getCastlingRights() const;

};