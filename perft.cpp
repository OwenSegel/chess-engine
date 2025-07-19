#include "board.hpp"
#include "move.hpp"
#include "interface_helper.hpp"
#include "precomputed_moves.hpp"
#include "undo.hpp"
#include <vector>
#include <iostream>
#include <chrono>
#include <string>

// captures - 0
// ep - 1
// castles - 2
// promos - 3
std::array<uint64_t, 4> moveTypes;
uint64_t totalNodes = 0;

uint64_t perft(Board& board, int depth)
{
    totalNodes++;
    if (depth == 0) return 1;

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    uint64_t nodes = 0;
    for (Move move : moves){
        // if (depth == 1){
        //     // castling was being counted as a capture because move.to was 0
        //     if (move.isShortCastle() || move.isLongCastle()) moveTypes[2]++;
        //     else{
        //         if (move.isEnPassant()) { moveTypes[0]++; moveTypes[1]++; }            
        //         else if (move.isPromotion()) moveTypes[3]++;
        //         int pieceToCapture = board.pieceAt(move.to());
        //         if (pieceToCapture != -1) moveTypes[0]++;
        //     }
            
        // }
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
    totalNodes++;
    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    uint64_t total = 0;

    for (const auto& move : moves){
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);

        uint64_t count = perft(board, depth - 1);
        total += count;

        board.unmakeMove(move, undo);

        printMove(move, move.isEnPassant() || board.pieceAt(move.to()) != -1);
        std::cout << ": " << count << "\n";
    }

    return total;

}

int main()
{

    precomputeMoves();

    Board board;
    printBoard(board.getBitboards());
    uint64_t total = 0ULL;
    int iterations = 1;
    int depth = 6;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) total += perftDivide(board, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Generated In: " << elapsed.count() << " seconds\n";
    std::cout << (totalNodes/elapsed.count()) << " Nodes Per Second\n";
    std::cout << "Nodes: " << (total/iterations) << "\n";
    std::cout << "Captures: " << moveTypes[0]
              << ", EPs: " << moveTypes[1]
              << ", Castles: " << moveTypes[2]
              << ", Promotions: " << moveTypes[3] << "\n";
}
