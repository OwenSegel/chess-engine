#include "move_gen/move.hpp"
#include <cstdint>

enum Type : uint8_t {
    Normal = 0,
    Promotion = 1,
    ShortCastle = 2,
    LongCastle = 3,
    EnPassant = 4
};

static constexpr int kingOffset = 56;

static constexpr int beforeCastleKingIdx = 4;
static constexpr int afterShortCastleKingIdx = 6;
static constexpr int afterLongCastleKingIdx = 2;

// bits 0-5 - from (0-63)
// bits 6-11 - to (0-63)
// bits 12-14 - piece type (0-5)
// bits 15-17 - move type (0-4)
// bits 18-20 - promo piece type (0-5)

// Constructors
Move::Move() { data_ = 0; }
Move::Move(int from, int to, int pieceType, Move::Type type, int promo)
{
    data_ = from
            | (to << 6)
            | (pieceType << 12)
            | (static_cast<int>(type) << 15)
            | (promo << 18);
}
bool Move::operator==(const Move& other) const { return data_ == other.data_; }
bool Move::operator!=(const Move& other) const { return data_ != other.data_; }

Move Move::ShortCastle(bool turn)
{
    return Move((turn ? 0 : kingOffset) + beforeCastleKingIdx, (turn ? 0 : kingOffset) + afterShortCastleKingIdx, 0, Type::ShortCastle);
}
Move Move::LongCastle(bool turn)
{
    return Move((turn ? 0 : kingOffset) + beforeCastleKingIdx, (turn ? 0 : kingOffset) + afterLongCastleKingIdx, 0, Type::LongCastle);
}
Move Move::EnPassant(int from, int to) { return Move(from, to, 0, Type::EnPassant); }

// Getters
int Move::from() const { return data_ & 0b111111; }
int Move::to() const { return (data_ >> 6) & 0b111111; }
int Move::pieceType() const { return (data_ >> 12) & 0b111; }
Move::Type Move::type() const { return static_cast<Type>((data_ >> 15) & 0b111); }
int Move::promotionPiece() const { return (data_ >> 18) & 0b111; }

// Flags
bool Move::isPromotion() const { return type() == Type::Promotion; }
bool Move::isShortCastle() const { return type() == Type::ShortCastle; }
bool Move::isLongCastle() const { return type() == Type::LongCastle; }
bool Move::isEnPassant() const { return type() == Type::EnPassant; }
bool Move::isCastle() const { return isShortCastle() || isLongCastle(); }
bool Move::isNullMove() const { return data_ == 0; }