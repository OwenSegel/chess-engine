#pragma once

#include <array>

static constexpr std::array<int, 64> Pawns = {
        0,   0,   0,   0,   0,   0,   0,   0,
    50,  50,  50,  50,  50,  50,  50,  50,
    10,  10,  20,  30,  30,  20,  10,  10,
        5,   5,  10,  25,  25,  10,   5,   5,
        0,   0,   0,  20,  20,   0,   0,   0,
        5,  -5, -10,   0,   0, -10,  -5,   5,
        5,  10,  10, -20, -20,  10,  10,   5,
        0,   0,   0,   0,   0,   0,   0,   0
};

static constexpr std::array<int, 64> PawnsEnd = {
        0,   0,   0,   0,   0,   0,   0,   0,
    80,  80,  80,  80,  80,  80,  80,  80,
    50,  50,  50,  50,  50,  50,  50,  50,
    30,  30,  30,  30,  30,  30,  30,  30,
    20,  20,  20,  20,  20,  20,  20,  20,
    10,  10,  10,  10,  10,  10,  10,  10,
    10,  10,  10,  10,  10,  10,  10,  10,
        0,   0,   0,   0,   0,   0,   0,   0
};

static constexpr std::array<int, 64> Rooks =  {
    0,  0,  0,  0,  0,  0,  0,  0,
    5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    0,  0,  0,  5,  5,  0,  0,  0
};
static constexpr std::array<int, 64> Knights = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50,
};
static constexpr std::array<int, 64> Bishops =  {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20,
};
static constexpr std::array<int, 64> Queens =  {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
    -5,   0,  5,  5,  5,  5,  0, -5,
    0,    0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};
static constexpr std::array<int, 64> KingStart = 
{
    -80, -70, -70, -70, -70, -70, -70, -80, 
    -60, -60, -60, -60, -60, -60, -60, -60, 
    -40, -50, -50, -60, -60, -50, -50, -40, 
    -30, -40, -40, -50, -50, -40, -40, -30, 
    -20, -30, -30, -40, -40, -30, -30, -20, 
    -10, -20, -20, -20, -20, -20, -20, -10, 
    20,  20,  -5,  -5,  -5,  -5,  20,  20, 
    20,  30,  10,   0,   0,  10,  30,  20
};

static constexpr std::array<int, 64> KingEnd = 
{
    -20, -10, -10, -10, -10, -10, -10, -20,
    -5,   0,   5,   5,   5,   5,   0,  -5,
    -10, -5,   20,  30,  30,  20,  -5, -10,
    -15, -10,  35,  45,  45,  35, -10, -15,
    -20, -15,  30,  40,  40,  30, -15, -20,
    -25, -20,  20,  25,  25,  20, -20, -25,
    -30, -25,   0,   0,   0,   0, -25, -30,
    -50, -30, -30, -30, -30, -30, -30, -50
};

static constexpr std::array<std::array<int, 64>, 8> tables =
{Pawns, PawnsEnd, Knights, Bishops, Rooks, Queens, KingStart, KingEnd};

constexpr std::array<int, 64> flip(const std::array<int,64>& arr)
{
    std::array<int,64> out = {};
    for (int i = 0; i < 64; i++) out[i] = arr[i ^ 56]; // flip vertically
    return out;
}

static constexpr std::array<int,64> PawnsBlack = flip(Pawns);
static constexpr std::array<int,64> PawnsEndBlack = flip(PawnsEnd);
static constexpr std::array<int,64> KnightsBlack = flip(Knights);
static constexpr std::array<int,64> BishopsBlack = flip(Bishops);
static constexpr std::array<int,64> RooksBlack = flip(Rooks);
static constexpr std::array<int,64> QueensBlack = flip(Queens);
static constexpr std::array<int,64> KingStartBlack = flip(KingStart);
static constexpr std::array<int,64> KingEndBlack = flip(KingEnd);

static constexpr std::array<std::array<int, 64>, 8> tablesBlack =
{PawnsBlack, PawnsEndBlack, KnightsBlack, BishopsBlack, RooksBlack, QueensBlack, KingStartBlack, KingEndBlack};

static constexpr int BOARD_SIZE = 64;
static constexpr int MAX_SHIELD = 6; // 3 forward + 3 two-forward

// Check validity of square index (0..63)
static const bool isValidSquare(int sq) { return sq >= 0 && sq < BOARD_SIZE; }

// Compute file and rank
static const int fileOf(int sq){ return sq & 7; }
static const int rankOf(int sq){ return sq >> 3; }

// Compute shield squares for one square and one color
static const std::array<int, MAX_SHIELD> createPawnShieldWhite(int sq){
    std::array<int, MAX_SHIELD> arr{};
    arr.fill(-1);
    int r = rankOf(sq);
    int f = fileOf(sq);
    int idx = 0;
    // rank+1
    for(int fo = -1; fo <= 1; fo++){
        int f2 = f + fo;
        int r2 = r + 1;
        if(f2 >= 0 && f2 < 8 && r2 < 8){
            arr[idx++] = r2 * 8 + f2;
        }
    }
    // rank+2
    for(int fo = -1; fo <= 1; fo++){
        int f2 = f + fo;
        int r2 = r + 2;
        if(f2 >= 0 && f2 < 8 && r2 < 8){
            arr[idx++] = r2 * 8 + f2;
        }
    }
    return arr;
}

static const std::array<int, MAX_SHIELD> createPawnShieldBlack(int sq){
    std::array<int, MAX_SHIELD> arr{};
    arr.fill(-1);
    int r = rankOf(sq);
    int f = fileOf(sq);
    int idx = 0;
    // rank-1
    for(int fo = -1; fo <= 1; fo++){
        int f2 = f + fo;
        int r2 = r - 1;
        if(f2 >= 0 && f2 < 8 && r2 >= 0){
            arr[idx++] = r2 * 8 + f2;
        }
    }
    // rank-2
    for(int fo = -1; fo <= 1; fo++){
        int f2 = f + fo;
        int r2 = r - 2;
        if(f2 >= 0 && f2 < 8 && r2 >= 0){
            arr[idx++] = r2 * 8 + f2;
        }
    }
    return arr;
}

// Tables
static const auto buildPawnShieldWhite(){
    std::array<std::array<int,MAX_SHIELD>, BOARD_SIZE> tbl{};
    for(int sq=0;sq<BOARD_SIZE;sq++){
        tbl[sq] = createPawnShieldWhite(sq);
    }
    return tbl;
}

static const auto buildPawnShieldBlack(){
    std::array<std::array<int,MAX_SHIELD>, BOARD_SIZE> tbl{};
    for(int sq=0;sq<BOARD_SIZE;sq++){
        tbl[sq] = createPawnShieldBlack(sq);
    }
    return tbl;
}

static const auto PawnShieldSquaresWhite = buildPawnShieldWhite();
static const auto PawnShieldSquaresBlack = buildPawnShieldBlack();

static const std::array<int, 64> getSizes(std::array<std::array<int,MAX_SHIELD>, BOARD_SIZE> arr)
{
    std::array<int, 64> sizes{};
    for(int sq=0;sq<64;sq++){
        int size = 0;
        for(int i=0;i<MAX_SHIELD;i++){
            if(arr[sq][i] != -1) size++;
        }
        sizes[sq] = size;
    }
    return sizes;
}

static const auto whiteSizes = getSizes(PawnShieldSquaresWhite);
static const auto blackSizes = getSizes(PawnShieldSquaresBlack);

// 1. Orthogonal distance between two squares
//    = difference in rank if same file, or difference in file if same rank, else 0
static const auto generateOrthogonalDistance(){
    std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE> dist{};
    for(int a=0;a<BOARD_SIZE;a++){
        for(int b=0;b<BOARD_SIZE;b++){
            int fa = fileOf(a), ra = rankOf(a);
            int fb = fileOf(b), rb = rankOf(b);
            if(fa == fb) dist[a][b] = std::abs(ra - rb);
            else if(ra == rb) dist[a][b] = std::abs(fa - fb);
            else dist[a][b] = 0; // not orthogonal
        }
    }
    return dist;
}

// 2. Center Manhattan distance
//    Center squares: d4 (27), e4 (28), d5 (35), e5 (36)
static const auto generateCenterManhattanDistance(){
    std::array<int, BOARD_SIZE> dist{};
    for(int sq=0;sq<BOARD_SIZE;sq++){
        int f = fileOf(sq);
        int r = rankOf(sq);

        // Manhattan distance to each center square
        int d1 = std::abs(f - 3) + std::abs(r - 3); // d4
        int d2 = std::abs(f - 4) + std::abs(r - 3); // e4
        int d3 = std::abs(f - 3) + std::abs(r - 4); // d5
        int d4 = std::abs(f - 4) + std::abs(r - 4); // e5

        // take minimum distance
        dist[sq] = std::min({d1,d2,d3,d4});
    }
    return dist;
}

static const auto OrthogonalDistance = generateOrthogonalDistance();
static const auto CenterManhattanDistance = generateCenterManhattanDistance();

static const uint64_t squareBB(int sq){ return 1ULL << sq; }

static const auto generateWhitePassedPawnMask(){
    std::array<uint64_t, BOARD_SIZE> mask{};
    for(int sq=0; sq<BOARD_SIZE; sq++){
        int f = fileOf(sq);
        int r = rankOf(sq);
        uint64_t bb = 0ULL;
        // scan forward ranks
        for(int rr = r+1; rr < 8; rr++){
            for(int df=-1; df<=1; df++){
                int ff = f + df;
                if(ff >= 0 && ff < 8){
                    bb |= squareBB(rr*8 + ff);
                }
            }
        }
        mask[sq] = bb;
    }
    return mask;
}

static const auto generateBlackPassedPawnMask(){
    std::array<uint64_t, BOARD_SIZE> mask{};
    for(int sq=0; sq<BOARD_SIZE; sq++){
        int f = fileOf(sq);
        int r = rankOf(sq);
        uint64_t bb = 0ULL;
        // scan backward ranks
        for(int rr = r-1; rr >= 0; rr--){
            for(int df=-1; df<=1; df++){
                int ff = f + df;
                if(ff >= 0 && ff < 8){
                    bb |= squareBB(rr*8 + ff);
                }
            }
        }
        mask[sq] = bb;
    }
    return mask;
}

static const auto WhitePassedPawnMask = generateWhitePassedPawnMask();
static const auto BlackPassedPawnMask = generateBlackPassedPawnMask();

// Build a mask for one file
static const uint64_t fileMask(int file){
    uint64_t bb = 0ULL;
    for(int rank=0; rank<8; rank++){
        bb |= 1ULL << (rank*8 + file);
    }
    return bb;
}

// Precompute all file masks
static const std::array<uint64_t,8> buildFileMasks(){
    std::array<uint64_t,8> arr{};
    for(int f=0; f<8; f++){
        arr[f] = fileMask(f);
    }
    return arr;
}

static const auto FileMasks = buildFileMasks();

// Generate adjacent file masks
static const auto generateAdjacentFileMasks(){
    std::array<uint64_t,8> arr{};
    for(int f=0; f<8; f++){
        uint64_t bb = 0ULL;
        if(f > 0)   bb |= FileMasks[f-1];
        if(f < 7)   bb |= FileMasks[f+1];
        arr[f] = bb;
    }
    return arr;
}

static const auto AdjacentFileMasks = generateAdjacentFileMasks();