#pragma once

#include "board/board.hpp"
#include <cstdint>
#include <random>

class Board;  // forward declaration

struct TTEntry
{
    enum Flag { EXACT, LOWERBOUND, UPPERBOUND };

    static constexpr int first10 = 0x3FF;
    static constexpr int first2 = 0b11;

    uint64_t zobristKey;  // 8 bytes
    int eval;             // 4 bytes
    Move bestMove;        // 4 bytes
    uint32_t data_;       // 4 bytes
    // 20 bytes total - 4 bytes extra

    TTEntry(); // default constructor
    TTEntry(uint64_t zk, int e, int depth, int g, int flag, Move m);

    int depth() const;
    int generation() const;
    int flag() const;
    Move move() const;

};

class TranspositionTable
{

    static constexpr uint64_t TT_SIZE = 1 << 22; // 64MB - 2,796,202 entries

    private:
        std::array<TTEntry, TT_SIZE> transpositionTable;
        int currentGeneration;

    public:
        TranspositionTable();
        TTEntry* getEntry(uint64_t key);
        void setGeneration(int generation);
        void removeEntry(const Board& board);
        void putEntry(uint64_t zk, int e, int depth, int flag, Move m);

};

uint64_t generateZobristKey(const Board& board);
uint64_t getZobristSizeToMove();
void generateZobristNumbers();