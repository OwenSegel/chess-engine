#include "bot/basic_bot.hpp"
#include "bot/transposition_table.hpp"
#include "bot/move_ordering.hpp"
#include "bot/scored_move.hpp"
#include "bot/opening_book.hpp"
#include "bot/nnue.hpp"
#include "bot/evaluation.hpp"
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
static NNUE nnue = NNUE();
static bool debugMode = false;
static int nodeCount = 0;
static Move pvTable[MAX_DEPTH][MAX_DEPTH];
static int pvLength[MAX_DEPTH];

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
     20,  20,   0, -10, -10,   0,  20,  20,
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
int evaluate(Board& board) { return newEvaluate(board); }

int quiescence(Board& board, int alpha, int beta, int ply)
{
    nodeCount++;

    // Stop search early
    if (stopSearch) return 0;
    if (board.isDraw()) return 0;

    bool inCheck = board.inCheck(board.turn());
    int stand_pat = evaluate(board);

    // Stand-pat only if not in check
    if (!inCheck){
        if (stand_pat >= beta) return beta;   // fail-high cutoff
        if (stand_pat > alpha) alpha = stand_pat;
    }

    // Generate moves
    std::vector<Move> moves;
    moves.reserve(40);
    if (inCheck) board.legalMoves(moves);            // evasions only
    else board.legalCapturesAndPromos(moves);       // captures & promotions

    if (moves.empty()){
        if (inCheck) return -MATE_SCORE + ply + 1; // checkmate
        return stand_pat;
    }

    // uint64_t key = board.getKey();
    uint64_t key = generateZobristKey(board);

    // TT lookup for depth 0
    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() == 0){
            if (entry->flag() == TTEntry::EXACT) return entry->eval;
            else if (entry->flag() == TTEntry::LOWERBOUND && entry->eval >= beta) return entry->eval;
            else if (entry->flag() == TTEntry::UPPERBOUND && entry->eval <= alpha) return entry->eval;
        }
    }

    int bestScore = MIN_EVAL;
    Move bestMove;

    for (const Move& move : moves){
        Undo undo;
        board.makeMove(move, undo);
        int score = -quiescence(board, -beta, -alpha, ply + 1);
        board.unmakeMove(move, undo);

        // Stop check
        if (stopSearch) return 0;

        if (score > bestScore){
            bestScore = score;
            bestMove = move;
        }

        if (score > alpha){
            alpha = score;
            if (alpha >= beta){
                // Only store TT entry if search was not stopped
                if (!stopSearch) tt.putEntry(key, alpha, 0, TTEntry::LOWERBOUND, move);
                return beta; // fail-high
            }
        }
    }

    // Only store TT entry if search was not stopped
    if (!stopSearch){
        TTEntry::Flag flag = (bestScore <= stand_pat) ? TTEntry::UPPERBOUND
                            : (bestScore >= beta) ? TTEntry::LOWERBOUND
                            : TTEntry::EXACT;
        tt.putEntry(key, bestScore, 0, flag, bestMove);
    }

    return alpha;
}

int negamax(Board& board, int depth, int alpha, int beta, int ply)
{
    nodeCount++;

    // Stop search early
    if (stopSearch) return 0;
    if (board.isDraw()) return 0;

    // Mate distance pruning
    if (alpha < -MATE_SCORE + ply) alpha = -MATE_SCORE + ply;
    if (beta  >  MATE_SCORE - ply) beta  =  MATE_SCORE - ply;
    if (alpha >= beta) return alpha;

    bool inCheck = board.inCheck(board.turn());

    int originalAlpha = alpha;
    // uint64_t key = board.getKey();
    uint64_t key = generateZobristKey(board);

    // TT lookup
    if (TTEntry* entry = tt.getEntry(key)){
        if (entry->depth() >= depth){
            if (entry->flag() == TTEntry::Flag::EXACT) return entry->eval;
            else if (entry->flag() == TTEntry::Flag::LOWERBOUND) alpha = std::max(alpha, entry->eval);
            else if (entry->flag() == TTEntry::Flag::UPPERBOUND) beta = std::min(beta, entry->eval);

            if (alpha >= beta) return entry->eval;
        }
    }

    // Generate moves
    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    if (moves.empty()) return inCheck ? -MATE_SCORE + ply + 1 : 0;

    // Leaf node: quiescence
    if (depth == 0) { pvLength[ply] = 0; return quiescence(board, alpha, beta, ply); }
    // if (depth <= 0) { pvLength[ply] = 0; return evaluate(board); }

    orderMoves(moves, board);

    int bestEval = MIN_EVAL;
    Move bestMove;

    for (const Move& move : moves){
        Undo undo;
        board.makeMove(move, undo);

        int eval = -negamax(board, depth - 1, -beta, -alpha, ply + 1);

        board.unmakeMove(move, undo);

        // Stop check during recursion
        if (stopSearch) return 0;

        if (eval > bestEval){
            if (debugMode){
                pvTable[ply][0] = move;
                for (int i = 0; i < pvLength[ply+1]; i++) pvTable[ply][i+1] = pvTable[ply+1][i];
                pvLength[ply] = pvLength[ply+1] + 1;
            }
            // set pv mode later
            bestEval = eval;
            bestMove = move;
        }

        alpha = std::max(alpha, eval);

        if (alpha >= beta){
            if (!board.isCapture(move) && !move.isPromotion()) addKillerMove(move, board.getPly());
            break; // beta cutoff
        }
    }

    // Only store TT entry if search was not stopped
    if (!stopSearch){
        TTEntry::Flag flag =  (bestEval <= originalAlpha) ? TTEntry::UPPERBOUND
                            : (bestEval >= beta) ? TTEntry::LOWERBOUND
                            : TTEntry::EXACT;
        tt.putEntry(key, bestEval, depth, flag, bestMove);
    }

    return bestEval;
}

ScoredMove iterativeDeepening(Board& board, int maxDepth)
{

    maxDepth = std::min(maxDepth, 64);
    int ply = board.getPly();
    tt.setGeneration(ply);

    // Remove TT entry for repetition detection at root
    tt.removeEntry(board);

    // Generate initial moves
    std::vector<Move> moves;
    moves.reserve(40);
    board.legalMoves(moves);

    ScoredMove bestMove = ScoredMove(0, moves[0]);

    // Prepare move ordering vectors
    std::vector<ScoredMove> thisOrder;
    thisOrder.reserve(moves.size());
    for (const Move& m : moves) thisOrder.emplace_back(0, m);

    std::vector<ScoredMove> nextOrder;
    nextOrder.reserve(moves.size());

    // Iterative deepening loop
    for (int depth = 1; depth <= maxDepth; depth++){
        bool firstMove = true;

        // if (debugMode) std::cout << "Depth: " << depth << " ";

        for (const ScoredMove& sm : thisOrder){
            Undo undo;
            board.makeMove(sm.move, undo);
            tt.removeEntry(board); // repetition detection fix

            int eval = 0;

            if (firstMove){
                eval = -negamax(board, depth - 1, MIN_EVAL, MAX_EVAL, 1);
                if (!stopSearch) bestMove = {eval, sm.move};
                firstMove = false;
                nextOrder.emplace_back(eval, sm.move);
                if (debugMode){
                    pvTable[ply][0] = sm.move;
                    // Copy child line into this ply
                    for (int i = 0; i < pvLength[ply + 1]; i++) pvTable[ply][i + 1] = pvTable[ply + 1][i];
                    pvLength[ply] = pvLength[ply + 1] + 1;
                }
                // if (debugMode) std::cout << " - Best Line: " << moveToUCI(bestMove.move) << " Eval: " << bestMove.eval;
            }
            else{
                int alpha = bestMove.eval - ASPIRATION_MARGIN;
                int beta  = bestMove.eval + ASPIRATION_MARGIN;
                eval = -negamax(board, depth - 1, -beta, -alpha, 1);

                // Re-search if outside aspiration window
                if (eval <= alpha || eval >= beta){
                    eval = -negamax(board, depth - 1, MIN_EVAL, MAX_EVAL, 1);
                    if (stopSearch) break;
                    if (bestMove.eval < eval){
                        bestMove = ScoredMove(eval, sm.move);
                        if (debugMode){
                            pvTable[ply][0] = sm.move;
                        
                            // Copy child line into this ply
                            for(int i = 0; i < pvLength[ply + 1]; i++){
                                pvTable[ply][i + 1] = pvTable[ply + 1][i];
                            }
                            pvLength[ply] = pvLength[ply + 1] + 1;
                        }
                        // if (debugMode) std::cout << " - Best Line: " << moveToUCI(bestMove.move) << " Eval: " << bestMove.eval;
                    }
                }

                nextOrder.emplace_back(eval, sm.move);
            }

            board.unmakeMove(sm.move, undo);
            if (stopSearch){
                if (debugMode){
                    std::cout << "Depth " << depth << " - CANCELLED - Principal Variation: ";
                    for (int i = 0; i < pvLength[0]; i++){
                        std::cout << moveToUCI(pvTable[0][i]); // replace with move-to-string
                        if (i < pvLength[0] - 1) std::cout << " ";
                    }
                    std::cout << ", Eval: " << bestMove.eval << std::endl;
                }
                return bestMove;
            }
        }
        if (debugMode){
            std::cout << "Depth " << depth << " Principal Variation: ";
            for (int i = 0; i < pvLength[0]; i++){
                std::cout << moveToUCI(pvTable[0][i]); // replace with move-to-string
                if (i < pvLength[0] - 1) std::cout << " ";
            }
            std::cout << ", Eval: " << bestMove.eval << std::endl;
        }
        // if (debugMode) std::cout << "\n";

        // Sort moves for next iteration
        std::sort(nextOrder.begin(), nextOrder.end(), [](const ScoredMove& a, const ScoredMove& b){
            return a.eval > b.eval; // descending
        });
        std::swap(thisOrder, nextOrder);
        nextOrder.clear();

        // Early termination on mate found
        if (stopSearch || abs(bestMove.eval) >= (MATE_SCORE - MAX_DEPTH - 1)) break;
    }

    return bestMove;
}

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

void loadNNUE(const std::string filename) { nnue = NNUE(filename); }
int staticEvalNNUE(Board& b) { return nnue.evaluate(b); }
void clearTT() { tt.clear(); }
void setStopSearch(bool b) { stopSearch = b; }
void setDebug(bool b) { debugMode = b; }