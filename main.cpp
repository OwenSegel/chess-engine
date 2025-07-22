#include "precomputed_moves.hpp"
#include "uci.hpp"
#include "basic_bot.hpp"
#include "board.hpp"
#include "transposition_table.hpp"

// Move randMove(Board& board)
// {
//     std::random_device rd;
//     std::mt19937 gen(rd());
//     std::uniform_real_distribution<> dist(0.0, 1.0);
//     std::vector<Move> moves;
//     moves.reserve(40);
//     board.legalMoves(moves);
//     return moves[static_cast<int>(dist(gen) * moves.size())];
// }

// undo vs copy benchmark

int main()
{

    precomputeMoves();
    generateZobristNumbers();
    uciLoop();

    // Board board;
    // int depth = 5;
    // printBoard(board.getBitboards());

    // while (!board.isGameOver()){
    //     Move move(0,0,0);
    //     if (board.turn()){
    //         int moveIdx = 0;
    //         std::vector<Move> moves;
    //         moves.reserve(40);
    //         board.legalMoves(moves);
    //         printMoveList(moves, board);
    //         std::cout << "Input Move Number: ";
    //         std::cin >> moveIdx;
    //         board.makeMove(moves[moveIdx]);
    //     }
    //     else move = basicBotBestMove(board, 6).move;
    //     int capturedPiece = board.pieceAt(move.to());
    //     board.makeMove(move);
    //     printBoard(board.getBitboards());
    //     std::cout << "\n";
    //     printMove(move, capturedPiece != -1);
    // }

    return 0;
}