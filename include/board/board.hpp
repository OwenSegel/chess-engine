#pragma once

#include "board/undo.hpp"
#include "move_gen/move.hpp"
#include "move_gen/move_generation.hpp"
#include "bot/transposition_table.hpp"
#include <array>
#include <cstdint>
#include <vector>
#include <sstream>

class Board
{

    private:
        std::array<uint64_t, 12> bitboards;
        std::array<int8_t, 64> pieceAtSquare;
        std::unordered_map<uint64_t, int> prevPositions;
        uint64_t currentZK;
        uint8_t halfmoveClock; // 50 move rule (pawn move or capture)
        uint16_t ply;
        int8_t epSquare;
        uint8_t castlingRights;
        bool whiteTurn;
        // uint64_t whitePieces;
        // uint64_t blackPieces;
        // uint64_t occupiedSquares;

    public:
        Board();
        void initPieceAtSquare();
        Board(std::string fen);
        int pieceToBitboardIdx(char c);
        std::string generateFen() const;
        void flipSides();
        int findPieceForMove(int type, int toSquare, int fromFile, int fromRank, bool whiteTurn);
        Move parseAlgebraicMove(const std::string &san);
        void legalMoves(std::vector<Move>& moves);
        void legalCapturesAndPromos(std::vector<Move>& moves);
        void checkLegalMoves(std::vector<Move>& moves);
        bool checkCastleLegality(bool isShortCastle) const;
        bool isCheck(const Move& move);
        bool isCapture(const Move& move);
        bool inCheck(bool turn) const;
        bool inMate(bool turn);
        bool inStalemate(bool turn);
        bool isInsufficientMaterial() const;
        bool isDrawByRepetition();
        bool is50MoveRule() const;
        bool isDraw();
        // //
        int repNum();
        // //
        bool isGameOver();
        int findKing(bool whiteKing) const;
        bool isEndgame() const;
        void nullMove();
        void makeMove(const Move& move, Undo& undo);
        void makeMoveNoRepetition(const Move& move, Undo& undo);
        int bareMakeMove(const Move& move);
        void castle(int afterCastleKingIdx, int beforeCastleRookIdx, int afterCastleRookIdx);
        void enPassant(int sqFrom, int enPassantSquare);
        int promote(int from, int to, int promoPiece);
        void unmakeMove(const Move& move, const Undo& undo);
        void bareUnmakeMove(const Move& move, const Undo& undo);
        void uncastle(int kingFrom, int kingTo, int rookFrom, int rookTo);
        void unEnPassant(int from, int to);
        void unpromote(int from, int to, int promoPieceType, int capturedPiece);
        int8_t pieceAt(int sq) const;
        void updateCastlingRights(const Move& move, int pieceType, int capturedPieceIdx, int to);
        const std::array<uint64_t, 12>& getBitboards() const;
        int enPassantSquare() const;
        bool turn() const;
        uint64_t getKey() const;
        uint64_t allPieces() const;
        uint64_t getWhitePieces() const;
        uint64_t getBlackPieces() const;
        int countPieces() const;
        uint16_t getPly() const;
        const std::array<int8_t, 64>& getPieceAtArray() const;
        uint8_t getHalfmoveClock() const;
        bool canCastleShortWhite() const;
        bool canCastleLongWhite() const;
        bool canCastleShortBlack() const;
        bool canCastleLongBlack() const;
        uint8_t getCastlingRights() const;

};