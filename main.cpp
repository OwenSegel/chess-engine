#include "board.hpp"
#include "move.hpp"
#include "interface_helper.hpp"
#include "magic_bitboards.hpp"
#include "random_bot.hpp"
#include "move_generation.hpp"
#include "undo.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <chrono>
#include <string>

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
        //     // castling was being counted as a capture because move.to was 0
        //     if (move.isShortCastle() || move.isLongCastle()) moveTypes[2]++;
        //     else{
        //         if (move.isEnPassant()) { moveTypes[0]++; moveTypes[1]++; }            
        //         else if (move.isPromotion()) moveTypes[3]++;
        //         int pieceToCapture = board.pieceAt(move.to());
        //         if (pieceToCapture != -1) moveTypes[0]++;
        //     }
            
        // }
        Undo undo = board.createUndo();
        undo.capturedPiece = board.makeMove(move);
        // board.makeMoveWithoutUndo(move);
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

    uint64_t total = 0;

    for (const auto& move : moves){
        // if (depth == 1){
            // castling was being counted as a capture because move.to was 0
            // if (move.isShortCastle() || move.isLongCastle()) moveTypes[2]++;
            // else{
            //     if (move.isEnPassant()) { moveTypes[0]++; moveTypes[1]++; }            
            //     else if (move.isPromotion()) moveTypes[3]++;
            //     int pieceToCapture = board.pieceAt(move.to());
            //     if (pieceToCapture != -1) moveTypes[0]++;
            // }
            
        // }
        // Board copy = board; // Use copy constructor
        // copy.makeMove(move);
        Undo undo = board.createUndo();
        undo.capturedPiece = board.makeMove(move);

        uint64_t count = perft(board, depth - 1);
        total += count;

        board.unmakeMove(move, undo);

        // printMove(move, board.pieceAt(move.from()), move.isEnPassant() || board.pieceAt(move.to()) != -1);
        // std::cout << ": " << count << "\n";
    }

    // std::cout << "Total: " << total << "\n";
    return total;

}

int main()
{

    initMagicBitboards();

    Board board;

    // std::vector<Move> moves;
    // moves.reserve(40);
    // printBitboard(generateAttackingMask(board, !board.turn()));
    // board.legalMoves(moves);
    // printMoveList(moves, board);

    uint64_t total = 0ULL;
    int iterations = 1;
    int depth = 6;
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) total += perftDivide(board, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Generated In: " << elapsed.count() << " seconds\n";
    std::cout << (total/elapsed.count()) << " Nodes Per Second\n";
    std::cout << "Nodes: " << (total/iterations) << "\n";
    // std::cout << "Captures: " << moveTypes[0]
    //           << ", EPs: " << moveTypes[1]
    //           << ", Castles: " << moveTypes[2]
    //           << ", Promotions: " << moveTypes[3] << "\n";

    // Board board("8/8/8/1pP5/8/8/8/8 w - b6 0 1");
    // printBoard(board.getBitboards());
    // std::vector<Move> moves;
    // moves.reserve(3);
    // board.legalMoves(moves);
    // printMoveList(moves, board);
    // if (moves[0].isEnPassant()) std::cout << "EP\n";
    // else std::cout << "Not EP\n";
    // board.makeMove(moves[0]);
    // printBoard(board.getBitboards());
    // int depth = 4;
    // while (!board.isGameOver()){
    //     Move move = randBotbestMove(board, depth).first;
    //     board.makeMove(move);
    // }

}