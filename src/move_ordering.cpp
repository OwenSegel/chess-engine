#include "move_ordering.hpp"
#include "scored_move.hpp"
#include "board.hpp"
#include <vector>
#include <array>
#include <algorithm>

static std::array<std::vector<Move>, 128> killerMoves;

int scoreMove(const Move& move, const Board& board)
{
    int score = 0;

    int captured = board.pieceAt(move.to());
    if (captured != -1) {
        // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
        score += 1000 * captured - board.pieceAt(move.from());
    }

    if (move.type() == Move::Type::Promotion)
        score += 8000;

    return score;
}


void addKillerMove(const Move& move, int ply)
{
    auto& killers = killerMoves[ply];
    if (killers.size() < 2){
        killers.push_back(move);
    }
    else if (killers[0] != move && killers[1] != move){
        killers[1] = killers[0];
        killers[0] = move;
    }
}

void orderMoves(std::vector<Move>& moves, Board& board)
{

    int ply = board.getPly();
    std::vector<ScoredMove> scored;
    scored.reserve(moves.size());
    // std::cout << moves.size() << "\n";

    for (const auto& move : moves){
        int score = 0;

        int capturedPiece = board.pieceAt(move.to());
        int movingPiece = move.pieceType();

        // if (board.isCheck(move)) score += 500;
        // MVV-LVA (Most Valuable Victim - Least Valuable Attacker)
        if (capturedPiece != -1) score += 1000 + (10 * capturedPiece - movingPiece);

        // Promotions are very valuable
        if (move.type() == Move::Type::Promotion) score += 2000 + move.promotionPiece() * 25; // Encourage queen over others

        // Castling — decent but lower priority
        if (move.isShortCastle() || move.isLongCastle()) score += 50;

        // Killer moves — only apply at non-capture, non-promotion moves
        if (capturedPiece == -1 && move.type() == Move::Type::Normal){
            const auto& killers = killerMoves[ply];
            if (!killers.empty() && move == killers[0]) score += 900;
            else if (killers.size() > 1 && move == killers[1]) score += 800;
        }

        scored.emplace_back(score, move);
    }

    std::sort(scored.begin(), scored.end());
    // if (board.turn()) std::sort(scored.begin(), scored.end());
    // else std::sort(scored.end(), scored.begin());

    for (int i = 0; i < moves.size(); i++) moves[i] = scored[i].move;

}

void initKillers()
{
    for (auto& k : killerMoves) { k.clear(); k.reserve(2); }
}