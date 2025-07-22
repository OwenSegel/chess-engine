#include "transposition_table.hpp"
#include "board.hpp"
#include <cstdint>
#include <unordered_set>
#include <vector>
#include <random>

TTEntry::TTEntry() : zobristKey(0), eval(0.0), bestMove(), data_(0) {}

TTEntry::TTEntry(uint64_t zk, double e, int depth, int flag, Move m)
    : zobristKey(zk), eval(e), bestMove(m),
      data_((depth & first10) | ((currentGeneration & first10) << 10) | ((flag & first2) << 20)) {}

int TTEntry::depth() const { return data_ & first10; }
int TTEntry::generation() const { return (data_ >> 10) & first10; }
int TTEntry::flag() const { return (data_ >> 20) & first2; }



TranspositionTable::TranspositionTable()
{
    for (size_t i = 0; i < TT_SIZE; i++){
        transpositionTable[i] = TTEntry(); // default initialize each entry
    }
}

TTEntry* TranspositionTable::getEntry(uint64_t key)
{
    TTEntry* entry = &transpositionTable[key & (TT_SIZE - 1)];
    if (entry->zobristKey == key) return entry; // match
    else return nullptr; // no valid entry
}

void TranspositionTable::putEntry(TTEntry entry)
{
    transpositionTable[entry.zobristKey & (TT_SIZE - 1)] = entry;
}

void TranspositionTable::putEntry(uint64_t zk, double e, int depth, int flag, Move m)
{
    transpositionTable[zk & (TT_SIZE - 1)] = TTEntry(zk, e, depth, flag, m);
}

static uint64_t zobristTable[12][64];
static uint64_t zobristSideToMove;
static uint64_t zobristCastlingRights[16];
static uint64_t zobristEnPassantFile[8];

uint64_t generateZobristKey(const Board& board)
{

    uint64_t key = 0;

    for (int square = 0; square < 64; square++){
        int piece = board.pieceAt(square);
        if (piece != -1) key ^= zobristTable[piece][square];
    }

    if (board.turn()) key ^= zobristSideToMove;

    key ^= zobristCastlingRights[board.getCastlingRights()];

    if (board.enPassantSquare() != -1){
        int file = board.enPassantSquare() & 7; // & 7 same as % 8
        key ^= zobristEnPassantFile[file];
    }

    return key;
}

void generateZobristNumbers()
{
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist;

    for (int p = 0; p < 12; p++) for (int sq = 0; sq < 64; sq++) zobristTable[p][sq] = dist(rng);
    zobristSideToMove = dist(rng);
    for (int i = 0; i < 16; i++) zobristCastlingRights[i] = dist(rng);
    for (int i = 0; i < 8; i++) zobristEnPassantFile[i] = dist(rng);
}