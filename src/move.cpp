#include <string>
#include "move.hpp"

enum class Type : uint8_t {
    Normal,
    Promotion,
    ShortCastle,
    LongCastle,
    EnPassant
};

int from_;
int to_;
Type type_;
int promotionPiece_; // Only valid if type_ == Promotion

// Normal move
Move::Move(int from, int to)
    : from_(from), to_(to), type_(Type::Normal), promotionPiece_(0) {}

// Promotion move
Move::Move(int from, int to, int promotionPiece)
    : from_(from), to_(to), type_(Type::Promotion), promotionPiece_(promotionPiece) {}

std::string Move::toString() const
{

    if (isShortCastle()) return "O-O";
    else if (isLongCastle()) return "O-O-O";

    char files[] = "abcdefgh";
    int fromFile = from_ % 8;
    int fromRank = from_ / 8;
    int toFile = to_ % 8;
    int toRank = to_ / 8;

    std::string str;
    str += files[fromFile];
    str += std::to_string(fromRank + 1);
    str += files[toFile];
    str += std::to_string(toRank + 1);
    return str;

}

// Castling moves
Move Move::ShortCastle() { return Move(Type::ShortCastle); }
Move Move::LongCastle() { return Move(Type::LongCastle); }

// En passant move
Move::Move(int from, int to, bool isEnPassant)
    : from_(from), to_(to), type_(Type::EnPassant), promotionPiece_(0) {}

// Getters
int Move::from() const { return from_; }
int Move::to() const { return to_; }
Move::Type Move::type() const { return type_; }
int Move::promotionPiece() const { return promotionPiece_; }

bool Move::isPromotion() const { return type_ == Type::Promotion; }
bool Move::isShortCastle() const { return type_ == Type::ShortCastle; }
bool Move::isLongCastle() const { return type_ == Type::LongCastle; }
bool Move::isEnPassant() const { return type_ == Type::EnPassant; }

// Private constructor for castling
Move::Move(Move::Type t) : from_(-1), to_(-1), type_(t), promotionPiece_(0) {}