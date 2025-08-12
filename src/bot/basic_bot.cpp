#include "bot/basic_bot.hpp"
#include "bot/transposition_table.hpp"
#include "bot/move_ordering.hpp"
#include "bot/scored_move.hpp"
#include "bot/opening_book.hpp"
#include "board/board.hpp"
#include "move_gen/move.hpp"
#include "interface/uci.hpp"
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
#include <array>
#include <iostream>

static TranspositionTable tt;
static std::atomic<bool> stopSearch;
static bool debugMode = false;
static int nodeCount = 0;

static constexpr int ASPIRATION_MARGIN = 20;

const std::array<std::array<int, 64>, 64> generateLMRTable()
{
    std::array<std::array<int, 64>, 64> t;
    for (int d = 0; d < 64; d++){
        for (int m = 0; m < 64; m++){
            if (d < 2 || m < 3) t[d][m] = 0;
            else t[d][m] = (int)std::floor(0.33 + std::log((double)d) * std::log((double)m) / 2.25);
        }
    }
    return t;
}
const static auto LMR_TABLE = generateLMRTable();

const std::array<int, 12> PIECE_VALUES = {
    100, 320, 330, 500, 900, 0,     // white: P, N, B, R, Q, K
    -100, -320, -330, -500, -900, 0 // black: p, n, b, r, q, k
};

const std::array<int, 64> PST_PAWN =
{
    0,   0,   0,   0,   0,   0,   0,   0,
   50,  50,  50,  50,  50,  50,  50,  50,
   10,  10,  20,  30,  30,  20,  10,  10,
    5,   5,  10,  25,  25,  10,   5,   5,
    0,   0,   0,  20,  20,   0,   0,   0,
    5,  -5, -10,   0,   0, -10,  -5,   5,
   50,  25,  10, -20, -20,  10,  25, 50,
    0,   0,   0,   0,   0,   0,   0,   0
};
const std::array<int, 64> PST_KNIGHT =
{
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20,   0,   5,   5,   0, -20, -40,
    -30,   5,  10,  15,  15,  10,   5, -30,
    -30,   0,  15,  20,  20,  15,   0, -30,
    -30,   5,  15,  20,  20,  15,   5, -30,
    -30,   0,  10,  15,  15,  10,   0, -30,
    -40, -20,   0,   0,   0,   0, -20, -40,
    -50, -100, -30, -30, -30, -30, -100, -50
};
const std::array<int, 64> PST_BISHOP =
{
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,  10,  10,   5,   0, -10,
    -10,   5,   5,  10,  10,   5,   5, -10,
    -10,   0,  10,  10,  10,  10,   0, -10,
    -10,  10,  10,  10,  10,  10,  10, -10,
    -10,   5,   0,   0,   0,   0,   5, -10,
    -20, -10, -30, -10, -10, -30, -10, -20
};
const std::array<int, 64> PST_ROOK =
{
    0,   0,   0,   0,   0,   0,   0,   0,
    5,  10,  10,  10,  10,  10,  10,   5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
   -5,   0,   0,   0,   0,   0,   0,  -5,
    0,   0,   0,   5,   5,   0,   0,   0
};
const std::array<int, 64> PST_QUEEN =
{
    -20, -10, -10,  -5,  -5, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,   5,   5,   5,   0, -10,
     -5,   0,   5,   5,   5,   5,   0,  -5,
      0,   0,   5,   5,   5,   5,   0,  -5,
    -10,   5,   5,   5,   5,   5,   0, -10,
    -10,   0,   5,   0,   0,   0,   0, -10,
    -20, -10, -10,  -5,  -5, -10, -10, -20
};
const std::array<int, 64> PST_KING_MID =
{
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
     20,  20,   0,   0,   0,   0,  20,  20,
     20,  30,  10,   0,   0,  10,  30,  20
};
const std::array<int, 64> PST_KING_END =
{
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10,   0,   0, -10, -20, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -30,   0,   0,   0,   0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50
};
const std::array<const std::array<int, 64>, 5> PST_TABLES = { PST_PAWN, PST_KNIGHT, PST_BISHOP, PST_ROOK, PST_QUEEN };
const int KING_SAFETY_BONUS = 2;

int mirror(int sq) { return sq ^ 56; }
int evaluate(const Board& board)
{
    auto& bitboards = board.getBitboards();
    int eval = 0;
    for (int i = 0; i < 5; i++) FOR_EACH_BIT(bitboards[i], sq) eval += PST_TABLES[i][sq] + PIECE_VALUES[i];
    for (int i = 6; i < 11; i++) FOR_EACH_BIT(bitboards[i], sq) eval += -PST_TABLES[i-6][mirror(sq)] + PIECE_VALUES[i];

    int totalPhase = 24; // Total phase value: 4 rooks + 4 knights/bishops + 1 queen each side
    int phase = totalPhase;

    phase -= 4 * __builtin_popcountll(bitboards[4]);    // white queens
    phase -= 4 * __builtin_popcountll(bitboards[10]);   // black queens
    phase -= 2 * __builtin_popcountll(bitboards[3]);    // white rooks
    phase -= 2 * __builtin_popcountll(bitboards[9]);    // black rooks
    phase -= __builtin_popcountll(bitboards[2]);        // white bishops
    phase -= __builtin_popcountll(bitboards[8]);        // black bishops
    phase -= __builtin_popcountll(bitboards[1]);        // white knights
    phase -= __builtin_popcountll(bitboards[7]);        // black knights
    phase = std::max(phase, 0);
    int kingSquare = board.findKing(true);
    int mgScore = PST_KING_MID[kingSquare];
    int egScore = PST_KING_END[kingSquare];
    int kingScore = (egScore * phase + mgScore * (totalPhase - phase)) / totalPhase;
    uint64_t surroundingSquares = kingMoves(kingSquare);
    kingScore += __builtin_popcountll(surroundingSquares & board.getColorPieces(true)) * KING_SAFETY_BONUS * (totalPhase - phase);

    kingSquare = board.findKing(false);
    mgScore = PST_KING_MID[mirror(kingSquare)];
    egScore = PST_KING_END[mirror(kingSquare)];
    kingScore -= (egScore * phase + mgScore * (totalPhase - phase)) / totalPhase;
    surroundingSquares = kingMoves(kingSquare);
    kingScore -= __builtin_popcountll(surroundingSquares & board.getColorPieces(false)) * KING_SAFETY_BONUS * (totalPhase - phase);

    // add king score
    return (eval + kingScore) * (board.turn() ? 1 : -1);
}

int quiescence(Board& board, int alpha, int beta, int ply)
{

    nodeCount++;

    if (stopSearch) return 0;
    if (board.isDraw()) return 0;

    bool inCheck = board.inCheck(board.turn());
    int stand_pat = evaluate(board);

    // No stand-pat if in check — must generate all evasions
    if (!inCheck){
        if (stand_pat >= beta) return beta; // fail-high cutoff
        if (stand_pat > alpha) alpha = stand_pat;
    }

    std::vector<Move> moves;
    moves.reserve(40);

    if (inCheck) board.legalMoves(moves);
    else board.legalCapturesAndPromos(moves);

    if (moves.empty()){
        if (board.inCheck(board.turn())) return -MATE_SCORE + ply + 1; // Checkmate
        return stand_pat;
    }

    uint64_t key = generateZobristKey(board);

    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() == 0){
            if (entry->flag() == TTEntry::EXACT) return entry->eval;
            if (entry->flag() == TTEntry::LOWERBOUND && entry->eval >= beta) return entry->eval;
            if (entry->flag() == TTEntry::UPPERBOUND && entry->eval <= alpha) return entry->eval;
        }
    }

    int bestScore = MIN_EVAL;
    Move bestMove;

    for (const Move& move : moves){

        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        board.updatePrevPosition(true);

        int score = -quiescence(board, -beta, -alpha, ply + 1);

        board.updatePrevPosition(false);
        board.unmakeMove(move, undo);

        if (score > bestScore){ bestScore = score; bestMove = move; } 
        if (score > alpha){
            alpha = score;
            if (alpha >= beta){
                tt.putEntry(key, alpha, 0, TTEntry::LOWERBOUND, move);
                return beta; // fail-high
            }
        }
    }

    TTEntry::Flag flag = (bestScore <= stand_pat) ? TTEntry::UPPERBOUND : (bestScore >= beta) ? TTEntry::LOWERBOUND : TTEntry::EXACT;

    tt.putEntry(key, bestScore, 0, flag, bestMove);
    return alpha;

}

int negamax(Board& board, int depth, int alpha, int beta, int ply)
{

    nodeCount++;
    if (stopSearch) return 0;
    if (board.isDraw()) return 0;

    if (alpha < -MATE_SCORE + ply) alpha = -MATE_SCORE + ply;
    if (beta > MATE_SCORE - ply) beta = MATE_SCORE - ply;
    if (alpha >= beta) return alpha;

    bool inCheck = board.inCheck(board.turn());

    if (depth >= 3 && !inCheck && !board.isEndgame()){
        board.nullMove();
        int R = 2 + (depth >= 6);
        int nullEval = -negamax(board, depth - R - 1, -beta, -beta + 1, ply + 1);
        board.nullMove();
        if (nullEval >= beta) return beta;
    }

    int originalAlpha = alpha;
    uint64_t key = generateZobristKey(board);

    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() >= depth){
            if (entry->flag() == TTEntry::Flag::EXACT) return entry->eval;
            else if (entry->flag() == TTEntry::Flag::LOWERBOUND) alpha = std::max(alpha, entry->eval);
            else if (entry->flag() == TTEntry::Flag::UPPERBOUND) beta = std::min(beta, entry->eval);
            if (alpha >= beta) return entry->eval;
        }
    }

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    if (moves.empty()) return inCheck ? -MATE_SCORE + ply + 1 : 0;

    if (depth == 0) return quiescence(board, alpha, beta, ply);
    // if (depth == 0) return evaluate(board);

    orderMoves(moves, board);

    int bestEval = MIN_EVAL;
    Move bestMove;
    int moveIdx = 0;

    for (const Move& move : moves){
        moveIdx++;
        Undo undo;
        board.createUndo(undo);
        undo.capturedPiece = board.makeMove(move);
        board.updatePrevPosition(true);

        int eval = MIN_EVAL;
        int newDepth = depth - 1;

        // if (depth >= 3 &&
        //     moveIdx >= 3 &&
        //     !board.isCapture(move) &&
        //     !move.isPromotion() &&
        //     !board.inCheck(board.turn()))
        // {
        //     int reduction = LMR_TABLE[std::min(depth, 63)][std::min(moveIdx, 63)];
        //     if (reduction > 0){
        //         int reducedEval = -negamax(board, newDepth - reduction, -alpha - 1, -alpha, ply + 1);
        //         if (reducedEval > alpha) eval = -negamax(board, newDepth, -beta, -alpha, ply + 1);
        //         else eval = reducedEval;
        //     }
        //     else eval = -negamax(board, newDepth, -beta, -alpha, ply + 1);
        // }
        // else eval = -negamax(board, newDepth, -beta, -alpha, ply + 1);
        eval = -negamax(board, newDepth, -beta, -alpha, ply + 1);

        board.updatePrevPosition(false);
        board.unmakeMove(move, undo);

        if (eval > bestEval) { bestMove = move; bestEval = eval; }
        alpha = std::max(alpha, eval);

        if (alpha >= beta){
            if (!board.isCapture(move) && !move.isPromotion()) addKillerMove(move, board.getPly());
            break;
        }
    }

    TTEntry::Flag flag = (bestEval <= originalAlpha) ? TTEntry::UPPERBOUND : (bestEval >= beta) ? TTEntry::LOWERBOUND : TTEntry::EXACT;
    tt.putEntry(key, bestEval, depth, flag, bestMove);

    return bestEval;

}

ScoredMove iterativeDeepening(Board& board, int maxDepth)
{

    maxDepth = std::min(maxDepth, 64);
    int ply = board.getPly();
    tt.setGeneration(ply);

    // for draw by repetition detection:
    tt.removeEntry(board);

    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);
    ScoredMove bestMove = ScoredMove(evaluate(board), moves[0]);

    std::vector<ScoredMove> thisOrder;
    thisOrder.reserve(moves.size());
    for (int i = 0; i < moves.size(); i++) thisOrder.emplace_back(0, moves[i]);
    std::vector<ScoredMove> nextOrder;
    nextOrder.reserve(moves.size());

    for (int depth = 1; depth <= maxDepth; depth++){

        bool move0 = true;

        for (const ScoredMove& sm : thisOrder){

            Undo undo;
            board.createUndo(undo);
            undo.capturedPiece = board.makeMove(sm.move);
            tt.removeEntry(board); // repetition detection fix
            board.updatePrevPosition(true);

            int alpha = bestMove.eval - ASPIRATION_MARGIN;
            int beta = bestMove.eval + ASPIRATION_MARGIN;
            int eval = -negamax(board, depth - 1, -beta, -alpha, 1);

            if (eval <= alpha || eval >= beta) eval = -negamax(board, depth - 1, MIN_EVAL, MAX_EVAL, 1);

            board.updatePrevPosition(false);
            board.unmakeMove(sm.move, undo);

            if (move0) { bestMove = ScoredMove(eval, sm.move); move0 = false; }
            if (!stopSearch){
                nextOrder.emplace_back(eval, sm.move);
                if (bestMove.eval < eval) bestMove = ScoredMove(eval, sm.move);
            }

        }

        std::sort(nextOrder.begin(), nextOrder.end());
        std::swap(thisOrder, nextOrder);
        nextOrder.clear();

        if (debugMode && !stopSearch){
            std::cout << "Depth: " << depth << " - ";
            std::cout << "Best Move: " << moveToUCI(bestMove.move) << ", Eval: " << bestMove.eval << "\n";
        }

        if (stopSearch) break;
        if (abs(bestMove.eval) >= (MATE_SCORE - MAX_DEPTH - 1)) return bestMove;

    }

    return bestMove;
}

// returns UCI
std::string basicBotBestMove(Board& board, int maxDepth)
{
    std::string fen = board.generateFen();
    if (isPosInBook(fen)) return getNextMove(fen);
    nodeCount = 0;
    auto start = std::chrono::high_resolution_clock::now();
    ScoredMove sm = iterativeDeepening(board, maxDepth);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    if (debugMode){
        std::cout << "Time Taken: " << elapsed.count() << " seconds\n";
        std::cout << "NPS: " << (nodeCount/elapsed.count()) << "\n";
    }
    return moveToUCI(sm.move);
}

void setStopSearch(bool b) { stopSearch = b; }
void setDebug(bool b) { debugMode = b; }