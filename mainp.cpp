#include "board.hpp"
#include "move.hpp"
#include "interface_helper.hpp"
#include "precomputed_moves.hpp"
#include "move_generation.hpp"
#include "undo.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <thread>
#include <chrono>
#include <string>
#include <sstream>
#include <atomic>
// #include <thread>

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
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        nodes += perft(board, depth - 1);
        board.unmakeMove(move, undo);
    }
    return nodes;

}


uint64_t perftDivide(Board& board, int depth)
{

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    std::vector<std::thread> threads;
    std::atomic<uint64_t> total(0);

    for (const auto& move : moves) {
        Board boardCopy(board);
        boardCopy.makeMove(move);

        threads.emplace_back([&total](Board b, int d, Move m){
            uint64_t nodes = perft(b, d);
            total += nodes;
            printMove(m, b.pieceAt(m.to()), false);
            std::cout << ": " << nodes << "\n";
        }, boardCopy, depth - 1, move);
    }

    for (auto& t : threads) t.join();

    std::cout << "Total nodes: " << total << "\n";
    return total;
}

int main()
{

    precomputeMoves();

    Board board;//("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -");
    
    uint64_t total = 0ULL;
    int iterations = 1;
    int depth = 7;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) total += perftDivide(board, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Generated In: " << elapsed.count() << " seconds\n";
    std::cout << (total/elapsed.count()) << " Nodes Per Second\n";
    // std::cout << "Captures: " << moveTypes[0]
    //           << ", EPs: " << moveTypes[1]
    //           << ", Castles: " << moveTypes[2]
    //           << ", Promotions: " << moveTypes[3] << "\n";

}