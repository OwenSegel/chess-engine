#include "bot/transposition_table.hpp"
#include "board/board.hpp"
#include <cstdint>
#include <random>

TTEntry::TTEntry() : zobristKey(0), eval(0.0), bestMove(), data_(0) {}

TTEntry::TTEntry(uint64_t zk, int e, int depth, int g, int flag, Move m)
    : zobristKey(zk), eval(e), bestMove(m),
      data_((depth & first10) | ((g & first10) << 10) | ((flag & first2) << 20)) {}

int TTEntry::depth() const { return data_ & first10; }
int TTEntry::generation() const { return (data_ >> 10) & first10; }
int TTEntry::flag() const { return (data_ >> 20) & first2; }
Move TTEntry::move() const { return bestMove; }

TranspositionTable::TranspositionTable()
{
    for (size_t i = 0; i < TT_SIZE; i++) transpositionTable[i] = TTEntry(); // default initialize each entry
}

TTEntry* TranspositionTable::getEntry(uint64_t key)
{
    TTEntry* entry = &transpositionTable[key & (TT_SIZE - 1)];
    if (entry->zobristKey == key) return entry; // match
    else return nullptr; // no valid entry
}

void TranspositionTable::setGeneration(int generation) { currentGeneration = generation; }
void TranspositionTable::removeEntry(const Board& board) { transpositionTable[generateZobristKey(board) & (TT_SIZE - 1)] = TTEntry(); }

void TranspositionTable::putEntry(uint64_t zk, int e, int depth, int flag, Move m)
{
    TTEntry &entry = transpositionTable[zk & (TT_SIZE - 1)];

    if (entry.zobristKey == 0 ||
        entry.generation() != currentGeneration ||
        depth >= entry.depth()) {
        entry = TTEntry(zk, e, depth, currentGeneration, flag, m);
    } else if (entry.zobristKey != zk) {
        // Collision with different key: replace if new depth is close enough
        if (depth >= entry.depth() - 2) {
            entry = TTEntry(zk, e, depth, currentGeneration, flag, m);
        }
    }
}

std::array<uint64_t, 13 * 64> generateZobristTable()
{
    std::array<uint64_t, 13 * 64> table;
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist;
    for (int piece = 1; piece <= 12; piece++) for (int sq = 0; sq < 64; sq++) table[piece * 64 + sq] = dist(rng); // set 0-63 to 0
    return table;
}
uint64_t rand64Bit()
{
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist;
    return dist(rng);
}
std::array<uint64_t, 16> generateCastlingRightsTable()
{
    std::array<uint64_t, 16> table;
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist;
    for (int i = 0; i < 16; i++) table[i] = dist(rng); // set 0-63 to 0
    return table;
}
std::array<uint64_t, 8> generateEPFileTable()
{
    std::array<uint64_t, 8> table;
    std::mt19937_64 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> dist;
    for (int i = 0; i < 8; i++) table[i] = dist(rng); // set 0-63 to 0
    return table;
}

static const std::array<uint64_t, 13 * 64> zobristTable = generateZobristTable();
static const uint64_t zobristSideToMove = rand64Bit();
static const std::array<uint64_t, 16> zobristCastlingRights = generateCastlingRightsTable();
static const std::array<uint64_t, 8> zobristEnPassantFile = generateEPFileTable();

uint64_t generateZobristKey(const Board& board)
{

    const std::array<int, 64>& pieceArr = board.getPieceAtArray();
    uint64_t key = 0;
    for (int square = 0; square < 64; square++) key ^= zobristTable[(pieceArr[square] + 1) * 64 + square];

    if (board.turn()) key ^= zobristSideToMove;

    key ^= zobristCastlingRights[board.getCastlingRights()];

    if (board.enPassantSquare() != -1){
        int file = board.enPassantSquare() & 7; // & 7 same as % 8
        key ^= zobristEnPassantFile[file];
    }

    return key;
}