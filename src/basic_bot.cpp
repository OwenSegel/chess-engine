#include "board.hpp"
#include "move.hpp"
#include "basic_bot.hpp"
#include "move_ordering.hpp"
#include "scored_move.hpp"
#include "evaluate.hpp"
#include "precomputed_moves.hpp"
#include "transposition_table.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
#include <array>
#include <iostream>

static int nodesEvaluated = 0;
static int originalDepth = 6;
static TranspositionTable tt;
static std::atomic<bool> stopSearch;

static std::array<int, 12> pieceValues = {1, 3, 3, 5, 9, 0, -1, -3, -3, -5, -9, 0};

double evaluate(const Board& board)
{
    auto& bitboards = board.getBitboards();
    uint64_t moves = kingMoves(board.findKing(board.turn()));
    double add = __builtin_popcountll(board.ownPieces() & moves) * 0.3;
    double addBishopPair = (__builtin_popcountll(bitboards[7]) - __builtin_popcountll(bitboards[2])) * 0.5;
    double addPawn = 0;
    FOR_EACH_BIT(bitboards[0], square) { addPawn += abs(square%8-7)*0.1; }
    FOR_EACH_BIT(bitboards[6], square) { addPawn += abs(square%8-7)*(-0.1); }
    FOR_EACH_BIT(bitboards[1], square) { if ((square >> 3) == 0) addPawn -= 1.5; }
    FOR_EACH_BIT(bitboards[6], square) { if ((square >> 3) == 7) addPawn += 1.5; }
    FOR_EACH_BIT(bitboards[2], square) { if ((square >> 3) == 0) addPawn -= 1.5; }
    FOR_EACH_BIT(bitboards[7], square) { if ((square >> 3) == 7) addPawn += 1.5; }
    double materialValue = 0;
    for (int i = 0; i < 5; i++) materialValue += pieceValues[i] * __builtin_popcountll(bitboards[i]);
    for (int i = 6; i < 11; i++) materialValue += pieceValues[i] * __builtin_popcountll(bitboards[i]);
    return add + addPawn + addBishopPair + materialValue;
}

double negamax(Board& board, int depth, double alpha, double beta, int ply)
{
    if (stopSearch) return 
    nodesEvaluated++;

    uint64_t key = generateZobristKey(board);

    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() >= depth) {
            if (entry->flag() == TTEntry::Flag::EXACT) return entry->eval;
            else if (entry->flag() == TTEntry::Flag::LOWERBOUND) alpha = std::max(alpha, entry->eval);
            else if (entry->flag() == TTEntry::Flag::UPPERBOUND) beta = std::min(beta, entry->eval);

            if (alpha >= beta) return entry->eval;
        }
    }

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    if (moves.empty()){
        if (board.inCheck(board.turn())) return -MATE_SCORE + ply + 1;
        return 0;
    }

    if (depth == 0) return evaluate(board);

    orderMoves(moves, board);

    double bestEval = MIN_EVAL;
    Move bestMove;

    for (const Move& move : moves){
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);

        double eval = -negamax(board, depth - 1, -beta, -alpha, ply+1);

        board.unmakeMove(move, undo);

        if (eval > bestEval) { bestMove = move; bestEval = std::max(eval, bestEval); }
        alpha = std::max(alpha, eval);

        if (alpha >= beta){
            if (undo.capturedPiece == -1 && move.type() == Move::Type::Normal) addKillerMove(move, ply);
            break;
        }
    }

    uint8_t flag;
    if (bestEval <= alpha) flag = TTEntry::Flag::UPPERBOUND;
    else if (bestEval >= beta) flag = TTEntry::Flag::LOWERBOUND;
    else flag = TTEntry::Flag::EXACT;

    tt.putEntry(key, bestEval, depth, flag, bestMove);

    return bestEval;

}

ScoredMove iterativeDeepening(Board& board, int maxDepth)
{

    stopSearch = false;
    ScoredMove bestMove;
    nodesEvaluated = 0;
    int ply = board.getPly();

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    std::vector<ScoredMove> thisOrder;
    thisOrder.reserve(moves.size());
    for (int i = 0; i < moves.size(); i++) thisOrder.emplace_back(0, moves[i]);
    std::vector<ScoredMove> nextOrder;
    nextOrder.reserve(moves.size());

    for (int depth = 1; depth <= maxDepth; depth++){

        originalDepth = depth;

        for (const ScoredMove& sm : thisOrder){

            Undo undo;
            board.createUndo(undo);
            undo.capturedPiece = board.makeMove(sm.move);

            double eval = -negamax(board, depth - 1, MIN_EVAL, MAX_EVAL, 1);

            board.unmakeMove(sm.move, undo);
            if (!stopSearch) nextOrder.emplace_back(eval, sm.move);

        }

        std::sort(nextOrder.begin(), nextOrder.end());
        std::swap(thisOrder, nextOrder);
        nextOrder.clear();
        if (thisOrder.size() != 0) bestMove = thisOrder[0];
        // std::cout << "Depth " << depth << ": best move = ";
        // printMove(bestMove.move, board.isCapture(bestMove.move));
        // std::cout << " eval = " << bestMove.eval << "\n";
        if (abs(bestMove.eval) >= (MATE_SCORE - depth - 1)) return bestMove;

    }
    
    return bestMove;
}

ScoredMove normalSearch(Board& board, int maxDepth)
{

    Move bestMove;
    int bestEval = MIN_EVAL;
    nodesEvaluated = 0;
    int ply = board.getPly();

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    for (const Move& move : moves){

        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);

        int eval = -negamax(board, maxDepth - 1, MIN_EVAL, MAX_EVAL, 1);

        board.unmakeMove(move, undo);
        if (eval > bestEval) { bestEval = eval; bestMove = move; }

    }

    return ScoredMove(bestEval, bestMove);
}

ScoredMove basicBotBestMove(Board& board, int maxDepth)
{ return iterativeDeepening(board, maxDepth); }
// { return normalSearch(board, maxDepth); }

double benchmark(std::string fen, int depth)
{
    Board board(fen);
    auto start = std::chrono::high_resolution_clock::now();
    basicBotBestMove(board, depth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    return nodesEvaluated/elapsed.count();
}

void setStopSearch(bool b) { stopSearch = b; }