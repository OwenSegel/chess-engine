#include "board.hpp"
#include "move.hpp"
#include "interface_helper.hpp"
#include "magic_bitboards.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <thread>
#include <chrono>
#include <string>
#include <sstream>

// captures - 0
// ep - 1
// castles - 2
// promos - 3
std::array<uint64_t, 4> moveTypes;

uint64_t perft(Board& board, int depth)
{

    if (depth == 0) return 1;

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t nodes = 0;
    for (Move move : moves){
        // if (depth == 1){
        //     if (move.isEnPassant()) { moveTypes[0]++; moveTypes[1]++; }
        //     else if (move.isShortCastle() || move.isLongCastle()) moveTypes[2]++;
        //     else if (move.isPromotion()) moveTypes[3]++;
        //     int pieceToCapture = board.pieceAt(move.to());
        //     if (pieceToCapture != -1) moveTypes[0]++;
        // }
        Board next(board);
        next.makeMove(move);
        nodes += perft(next, depth - 1);
    }
    return nodes;

}

uint64_t perftDivide(Board& board, int depth)
{
    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t total = 0;

    for (const auto& move : moves){
        Board copy = board; // Use copy constructor
        copy.makeMove(move);

        uint64_t count = perft(copy, depth - 1);
        total += count;

        // printMove(move, copy.pieceAt(move.to()));
        // std::cout << ": " << count << "\n"; // You'll need to implement toString()
    }

    // std::cout << "Total: " << total << "\n";
    return total;

}

int main()
{

    initMagicBitboards(); 

    Board board;
    uint64_t total = 0ULL;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 10; i++) total += perftDivide(board, 5);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    // std::cout << "Generated In: " << elapsed.count() << " seconds\n";
    std::cout << (total/elapsed.count()) << " Nodes Per Second\n";

}