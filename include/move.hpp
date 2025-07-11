#pragma once

#include <string>

class Move
{

    public:
        enum class Type : uint8_t {
            Normal,
            Promotion,
            ShortCastle,
            LongCastle,
            EnPassant
        };
    private:
        int from_;
        int to_;
        Type type_;
        int promotionPiece_; // Only valid if type_ == Promotion

    public:
        Move(int from, int to);
        Move(int from, int to, int promotionPiece);
        std::string toString() const;
        static Move ShortCastle();
        static Move LongCastle();
        Move(int from, int to, bool isEnPassant);
        int from() const;
        int to() const;
        Type type() const;
        int promotionPiece() const;
        bool isPromotion() const;
        bool isShortCastle() const;
        bool isLongCastle() const;
        bool isEnPassant() const;

    private:
        // Private constructor for castling
        explicit Move(Type t);


};