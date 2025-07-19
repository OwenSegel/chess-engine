#include "board.hpp"
#include "move.hpp"
#include "basic_bot.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <random>
#include <iostream>

static int nodesEvaluated = 0;
static int originalDepth = 6;

static std::array<int, 12> pieceValues = {1, 3, 3, 5, 9, 0, -1, -3, -3, -5, -9, 0};

int evaluate(const Board& board)
{
    auto& bitboards = board.getBitboards();
    return pieceValues[0] * __builtin_popcountll(bitboards[0]) + pieceValues[1] * __builtin_popcountll(bitboards[1])
         + pieceValues[2] * __builtin_popcountll(bitboards[2]) + pieceValues[3] * __builtin_popcountll(bitboards[3]) 
         + pieceValues[4] * __builtin_popcountll(bitboards[4]) + pieceValues[6] * __builtin_popcountll(bitboards[6])
         + pieceValues[7] * __builtin_popcountll(bitboards[7]) + pieceValues[8] * __builtin_popcountll(bitboards[8])
         + pieceValues[9] * __builtin_popcountll(bitboards[9]) + pieceValues[10] * __builtin_popcountll(bitboards[10]);
}

int miniMax(Board& board, int depth, int alpha, int beta, bool maximizingPlayer)
{

    nodesEvaluated++;
    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    if (moves.empty()){
        if (board.inCheck(maximizingPlayer)) return (100000-(originalDepth-depth)-2) * (maximizingPlayer ? -1 : 1);
        return 0;
    }
    if (depth == 0) return evaluate(board); // leaf node

    if (maximizingPlayer){
        int maxEval = -1000000;
        for (const Move& move : moves){
            Undo undo;
            board.createUndo(undo);
            undo.capturedPiece = board.makeMove(move);
            int eval = miniMax(board, depth - 1, alpha, beta, false);
            board.unmakeMove(move, undo);
            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // beta cut-off
        }
        return maxEval;
    }
    else{
        int minEval = 1000000;
        for (const Move& move : moves){
            Undo undo;
            board.createUndo(undo);
            undo.capturedPiece = board.makeMove(move);
            int eval = miniMax(board, depth - 1, alpha, beta, true);
            board.unmakeMove(move, undo);
            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break; // alpha cut-off
        }
        return minEval;
    }

}

std::pair<Move, int> basicBotbestMove(Board& board, int depth)
{

    originalDepth = depth;

    nodesEvaluated = 0;
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    Move best = moves[0];
    int bestEval = -1000000;

    for (const Move& move : moves){
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        int eval = miniMax(board, depth - 1, -1000000, 1000000, false);
        if (eval > bestEval) {
            bestEval = eval;
            best = move;
        }
        board.unmakeMove(move, undo);
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "\n" << nodesEvaluated << " Nodes Evaluated In: " << elapsed.count() << " seconds ("
                                << (nodesEvaluated/elapsed.count()) << " nodes per second)\n";

    return {best, bestEval};

}