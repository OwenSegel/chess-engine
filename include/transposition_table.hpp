#pragma once

#include "board.hpp"
#include <cstdint>
#include <unordered_set>
#include <vector>
#include <random>

static int currentGeneration = 0;

struct TTEntry
{
    enum Flag { EXACT, LOWERBOUND, UPPERBOUND };

    static constexpr int first10 = 0x3FF;
    static constexpr int first2 = 0b11;

    uint64_t zobristKey;  // 8 bytes
    double eval;          // 8 bytes
    Move bestMove;        // 4 bytes
    uint32_t data_;       // 4 bytes
    // 24 bytes total - no padding

    TTEntry(); // default constructor
    TTEntry(uint64_t zk, double e, int depth, int flag, Move m);

    int depth() const;
    int generation() const;
    int flag() const;

};

class TranspositionTable
{

    static constexpr uint64_t TT_SIZE = 1 << 22; // 64MB - 2,796,202 entries

    private:
        std::array<TTEntry, TT_SIZE> transpositionTable;

    public:
        TranspositionTable();
        TTEntry* getEntry(uint64_t key);
        void putEntry(TTEntry entry);
        void putEntry(uint64_t zk, double e, int depth, int flag, Move m);

};

uint64_t generateZobristKey(const Board& board);
void generateZobristNumbers();