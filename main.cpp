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

uint64_t perft(Board& board, int depth)
{

    if (depth == 0) return 1;

    std::vector<Move> moves = board.legalMoves(); // Should generate only legal moves
    uint64_t nodes = 0;
    for (Move move : moves){
        Board next(board);
        next.makeMove(move);
        nodes += perft(next, depth - 1);
    }
    return nodes;

}

void perftDivide(Board& board, int depth) {
    auto moves = board.legalMoves();
    int total = 0;

    for (const auto& move : moves) {
        Board copy = board; // Use copy constructor
        copy.makeMove(move);

        int count = perft(copy, depth - 1);
        total += count;

        std::cout << move.toString() << ": " << count << "\n"; // You'll need to implement toString()
    }

    std::cout << "Total: " << total << "\n";
}

int main()
{

    initMagicBitboards();

    Board board;
    auto start = std::chrono::high_resolution_clock::now();
    perftDivide(board, 6);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Generated In: " << elapsed.count() << " seconds\n";
    

    // Board board;
    // printBoard(board.getBitboards());

    // std::random_device rd;
    // std::mt19937 gen(rd());
    // std::uniform_real_distribution<> dist(0.0, 1.0);
    // int moveNum = 0;
    // bool playerTurn = true;

    // while (!board.isGameOver() && moveNum < 1000){
    //     std::vector<Move> moves = board.legalMoves();
    //     printMoveList(moves, board);
    //     int moveIdx = 0;
    //     if (playerTurn){
    //         std::cout << "Input Move Number: ";
    //         std::cin >> moveIdx;
    //     }
    //     Move move = playerTurn ? moves[moveIdx-1] : moves[static_cast<int>(dist(gen) * moves.size())];
    //     board.makeMove(move);
    //     printUpdate(move, board);
    //     moveNum++;
    //     playerTurn = !playerTurn;
    // }

}