#include <cstdint>
#include <algorithm>
#include <array>
#include <vector>
#include <unordered_map>

static constexpr std::array<uint64_t, 64> rookMagicNumbers =
{
	0x9800040008110e0ULL,
	0x40049004402000ULL,
	0x2080200080081000ULL,
	0x3080100034880080ULL,
	0x120004102a010820ULL,
	0x200101600081421ULL,
	0x100044600018100ULL,
	0x280004500007480ULL,
	0x561c802040008000ULL,
	0x2804004200484ULL,
	0x101802001801004ULL,
	0x4053001000210902ULL,
	0x28801400080080ULL,
	0x6100800400060080ULL,
	0x4000804012210ULL,
	0x210013000281c2ULL,
	0x80004000c02000ULL,
	0x1008c004200140ULL,
	0x11808020001000ULL,
	0xa0010220042ULL,
	0x880808004000800ULL,
	0x1010008020400ULL,
	0x1109840092081003ULL,
	0xc20000a64104ULL,
	0x4140004080007082ULL,
	0x8100490200208204ULL,
	0x10820200102040ULL,
	0xa00b00100102ULL,
	0x81240080800800ULL,
	0x4020c0080420080ULL,
	0x1008100240600ULL,
	0x12100050024408eULL,
	0x40a04000800890ULL,
	0x120820442002500ULL,
	0x4081022001004230ULL,
	0x51300080800800ULL,
	0x820080011000500ULL,
	0x8000020080800400ULL,
	0x2081800600800100ULL,
	0x4010104082000504ULL,
	0x401400080228004ULL,
	0x1870200150004002ULL,
	0x24008022014a0010ULL,
	0x541900008008080ULL,
	0x80004008080ULL,
	0x20104020080104ULL,
	0x4004c0200010100ULL,
	0x220014400920001ULL,
	0x400e08005430100ULL,
	0x200184400080ULL,
	0x206a200100401100ULL,
	0x80820802100280ULL,
	0x180080040080ULL,
	0x21020008111c0200ULL,
	0x21000402001900ULL,
	0x410044088200ULL,
	0x2280403100220082ULL,
	0x2000420020908506ULL,
	0x2004200100506a41ULL,
	0x1401001000042009ULL,
	0x801001048000483ULL,
	0x1402000490080102ULL,
	0x48100088010204ULL,
	0x50041608402ULL
};
static constexpr std::array<uint64_t, 64> bishopMagicNumbers =
{
	0x184600810428084ULL,
	0x20821240410088ULL,
	0x90108204c20180ULL,
	0x8180a01a4110404ULL,
	0x802021001100160ULL,
	0x4d082b040000040ULL,
	0x8540460080022ULL,
	0x1541008090082200ULL,
	0x480070a102040240ULL,
	0x2000a0244041480ULL,
	0x100041800810081ULL,
	0x22082000000ULL,
	0x2040422019610ULL,
	0xa1909004200800ULL,
	0x10010431600820ULL,
	0x800d660201842410ULL,
	0x1a24400820044c04ULL,
	0x2a01110050302ULL,
	0xa08015004401222ULL,
	0x6102001422020400ULL,
	0x4040022020a4000ULL,
	0x4002000108020200ULL,
	0x20a4040101080204ULL,
	0x214508022021002ULL,
	0x3c0520c504281000ULL,
	0x88520021020600ULL,
	0x500011010200ULL,
	0x950044014040028ULL,
	0xc01001041004004ULL,
	0x90e0001004910ULL,
	0x204084041280cULL,
	0x8004024010844401ULL,
	0x1042202000040800ULL,
	0x1021040218204800ULL,
	0x24211008010400ULL,
	0x8028028080080200ULL,
	0x1048010010440204ULL,
	0x500c0c0421441002ULL,
	0x1109c10300320800ULL,
	0x80801104205014eULL,
	0x81880440031000ULL,
	0x401211110002000ULL,
	0x12402404405010ULL,
	0x8080002018050100ULL,
	0x201400091040204ULL,
	0xe0200040400080ULL,
	0x808010102000404ULL,
	0x804040b88a11600ULL,
	0x8201900868040cULL,
	0x4004441207700009ULL,
	0x80002219100150ULL,
	0x22400a020881400ULL,
	0x110341202020000ULL,
	0x100e40508020012ULL,
	0xa840469883010400ULL,
	0xa2002960a012000ULL,
	0x4411008a04a00404ULL,
	0x1100442208040400ULL,
	0x101d102884404ULL,
	0x200822008209800ULL,
	0x20012c028106408ULL,
	0xc021020210100ULL,
	0x104501080200ULL,
	0x10500208004414ULL
};

static std::array<uint64_t, 64> rookOccupancyMasks;
static std::array<uint64_t, 64> bishopOccupancyMasks;
static std::array<int, 64> numRelevantBitsRook;
static std::array<int, 64> numRelevantBitsBishop;
static std::array<std::unordered_map<uint64_t, uint64_t>, 64> rookMoveTable;
static std::array<std::unordered_map<uint64_t, uint64_t>, 64> bishopMoveTable;

// Given square (0..63), generate rook occupancy mask
static uint64_t generateRookOccupancyMask(int square)
{
    uint64_t mask = 0ULL;

    int rank = square / 8;
    int file = square % 8;

    // Horizontal (rank) - squares between file 1 and 6, excluding edges
    for (int f = file + 1; f < 7; f++)  // right side, exclude edge file 7
        mask |= 1ULL << (rank * 8 + f);
    for (int f = file - 1; f > 0; f--)  // left side, exclude edge file 0
        mask |= 1ULL << (rank * 8 + f);

    // Vertical (file) - squares between rank 1 and 6, excluding edges
    for (int r = rank + 1; r < 7; r++) // up, exclude edge rank 7
        mask |= 1ULL << (r * 8 + file);
    for (int r = rank - 1; r > 0; r--) // down, exclude edge rank 0
        mask |= 1ULL << (r * 8 + file);

    return mask;
}

// Generate rook attacks given blocker manually
static uint64_t computeRookAttacks(int sq, uint64_t blockers)
{

    uint64_t attacks = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Move upwards (rank increasing)
    for (int r = rank + 1; r < 8; r++) {
        int sqTo = r * 8 + file;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move downwards (rank decreasing)
    for (int r = rank - 1; r >= 0; r--) {
        int sqTo = r * 8 + file;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move right (file increasing)
    for (int f = file + 1; f < 8; f++) {
        int sqTo = rank * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Move left (file decreasing)
    for (int f = file - 1; f >= 0; f--) {
        int sqTo = rank * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    return attacks;
}

// Given square (0..63), generate bishop occupancy mask
static uint64_t generateBishopOccupancyMask(int sq)
{

    uint64_t mask = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Up-right
    for (int r = rank + 1, f = file + 1; r < 7 && f < 7; r++, f++)
        mask |= 1ULL << (r * 8 + f);

    // Up-left
    for (int r = rank + 1, f = file - 1; r < 7 && f > 0; r++, f--)
        mask |= 1ULL << (r * 8 + f);

    // Down-right
    for (int r = rank - 1, f = file + 1; r > 0 && f < 7; r--, f++)
        mask |= 1ULL << (r * 8 + f);

    // Down-left
    for (int r = rank - 1, f = file - 1; r > 0 && f > 0; r--, f--)
        mask |= 1ULL << (r * 8 + f);

    return mask;

}

// Generate bishop attacks given blocker manually
static uint64_t computeBishopAttacks(int sq, uint64_t blockers)
{

    uint64_t attacks = 0ULL;
    int rank = sq / 8;
    int file = sq % 8;

    // Directions: up-right, up-left, down-right, down-left
    // We'll move step-by-step until we hit edge or blocker
    // Up-right: rank+1, file+1
    for (int r = rank + 1, f = file + 1; r < 8 && f < 8; r++, f++) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break; // stop if blocked
    }

    // Up-left: rank+1, file-1
    for (int r = rank + 1, f = file - 1; r < 8 && f >= 0; r++, f--) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Down-right: rank-1, file+1
    for (int r = rank - 1, f = file + 1; r >= 0 && f < 8; r--, f++) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    // Down-left: rank-1, file-1
    for (int r = rank - 1, f = file - 1; r >= 0 && f >= 0; r--, f--) {
        int sqTo = r * 8 + f;
        attacks |= 1ULL << sqTo;
        if (blockers & (1ULL << sqTo)) break;
    }

    return attacks;

}

static std::array<uint64_t, 64> generateOccupancyMasks(bool isRook)
{
    std::array<uint64_t, 64> occupancyMasks;
    for (int sq = 0; sq < 64; sq++){
        occupancyMasks[sq] = isRook ? generateRookOccupancyMask(sq) : generateBishopOccupancyMask(sq);
    }
    return occupancyMasks;
}

static int countBits(uint64_t num)
{
    int count = 0;
    for (int i = 0; i < 64; i++) if (num & (1ULL << i)) count++;
    return count;
}

static std::array<int, 64> getNumRelevantBits(bool isRook)
{
    std::array<int, 64> relevantBits;
    for (int i = 0; i < 64; i++)
        relevantBits[i] = countBits(isRook ? rookOccupancyMasks[i] : bishopOccupancyMasks[i]);
    return relevantBits;
}

static std::vector<int> getBitsFromMask(uint64_t mask)
{
    std::vector<int> bits;
    for (int i = 0; i < 64; i++) if (mask & (1ULL << i)) bits.push_back(i);
    return bits;
}

// For a given occupancy mask, generate all blocker boards (subsets)
static std::vector<uint64_t> generateBlockerSubsets(uint64_t occupancyMask)
{
    std::vector<uint64_t> subsets;
    auto bits = getBitsFromMask(occupancyMask);
    int n = bits.size();

    int subsetCount = 1 << n;
    subsets.reserve(subsetCount);

    for (int subsetIndex = 0; subsetIndex < subsetCount; subsetIndex++){
        uint64_t subset = 0ULL;
        for (int bitIndex = 0; bitIndex < n; bitIndex++)
            if (subsetIndex & (1 << bitIndex)) subset |= 1ULL << bits[bitIndex];
        subsets.push_back(subset);
    }

    return subsets;
}

static std::unordered_map<uint64_t, uint64_t> generateMoveMapAtSquare(int square, bool isRook)
{

    uint64_t magic = isRook ? rookMagicNumbers[square] : bishopMagicNumbers[square];
    uint64_t occupancyMask = isRook ? rookOccupancyMasks[square] : bishopOccupancyMasks[square];
    std::vector<uint64_t> blockers = generateBlockerSubsets(occupancyMask);
    int n = blockers.size();
    std::vector<uint64_t> attacks;
    attacks.reserve(n);
    for (uint64_t blocker : blockers) 
        attacks.push_back(isRook ? computeRookAttacks(square, blocker) : computeBishopAttacks(square, blocker));
    int relevantBits = countBits(occupancyMask);

    std::unordered_map<uint64_t, uint64_t> map;
    bool fail = false;
    for (int i = 0; i < n; i++) {
        uint64_t index = (blockers[i] * magic) >> (64 - relevantBits);
        map[index] = attacks[i];
    }
    return map;

}

static std::array<std::unordered_map<uint64_t, uint64_t>, 64> generateMoveMap(bool isRook)
{
    std::array<std::unordered_map<uint64_t, uint64_t>, 64> moves;
    for (int sq = 0; sq < 64; sq++) moves[sq] = (generateMoveMapAtSquare(sq, isRook));
    return moves;
}

void initMagicBitboards()
{
    rookOccupancyMasks = generateOccupancyMasks(true);
    bishopOccupancyMasks = generateOccupancyMasks(false);
    numRelevantBitsRook = getNumRelevantBits(true);
    numRelevantBitsBishop = getNumRelevantBits(false);
    rookMoveTable = generateMoveMap(true);
    bishopMoveTable = generateMoveMap(false);
}

uint64_t bishopMoves(int sq, uint64_t allPieces, uint64_t ownPieces)
{
    uint64_t blockers = bishopOccupancyMasks[sq] & allPieces;
    return bishopMoveTable[sq][(blockers * bishopMagicNumbers[sq]) >> (64 - numRelevantBitsBishop[sq])] & ~ownPieces;
}

uint64_t rookMoves(int sq, uint64_t allPieces, uint64_t ownPieces)
{
    uint64_t blockers = rookOccupancyMasks[sq] & allPieces;
    return rookMoveTable[sq][(blockers * rookMagicNumbers[sq]) >> (64 - numRelevantBitsRook[sq])] & ~ownPieces;
}

uint64_t bishopMoves(int sq, uint64_t allPieces)
{
    uint64_t blockers = bishopOccupancyMasks[sq] & allPieces;
    return bishopMoveTable[sq][(blockers * bishopMagicNumbers[sq]) >> (64 - numRelevantBitsBishop[sq])];
}

uint64_t rookMoves(int sq, uint64_t allPieces)
{
    uint64_t blockers = rookOccupancyMasks[sq] & allPieces;
    return rookMoveTable[sq][(blockers * rookMagicNumbers[sq]) >> (64 - numRelevantBitsRook[sq])];
}