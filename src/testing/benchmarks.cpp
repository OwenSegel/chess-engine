#include "testing/benchmarks.hpp"
#include "testing/perft.hpp"
#include "board/board.hpp"

// for perft
// taken from https://www.chessprogramming.org/Perft_Results
int numPerftTests = 5;
int numPerftBenchmarks = 7;
std::array<Board, 7> perftBoards = {
    Board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),
    Board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -"),
    Board("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"),

    // flipped board
    Board("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"),
    Board("r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1"),

    Board("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8"),
    Board("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10")
};
std::array<std::array<std::array<int, 6>, 5>, 5> expectedOutcomes = 
{
    std::array<std::array<int, 6>, 5>{
        std::array<int, 6>{     0,   0, 0, 0,     0,   0},
        std::array<int, 6>{     0,   0, 0, 0,     0,   0},
        std::array<int, 6>{    34,   0, 0, 0,    12,   0},
        std::array<int, 6>{  1576,   0, 0, 0,   469,   8},
        std::array<int, 6>{ 82719, 258, 0, 0, 27351, 347}
    },
    std::array<std::array<int, 6>, 5>{
        std::array<int, 6>{        8,     0,       2,     0,       0,     0},
        std::array<int, 6>{      351,     1,      91,     0,       3,     0},
        std::array<int, 6>{    17102,    45,    3162,     0,     993,     1},
        std::array<int, 6>{   757163,  1929,  128013, 15172,   25523,    43},
        std::array<int, 6>{ 35043416, 73365, 4993637,  8392, 3309887, 30171}
    },
    std::array<std::array<int, 6>, 5>{
        std::array<int, 6>{     1,    0, 0, 0,     2,   0},
        std::array<int, 6>{    14,    0, 0, 0,    10,   0},
        std::array<int, 6>{   209,    2, 0, 0,   267,   0},
        std::array<int, 6>{  3348,  123, 0, 0,  1680,  17},
        std::array<int, 6>{ 52051, 1165, 0, 0, 52950,   0}
    },
    std::array<std::array<int, 6>, 5>{
        std::array<int, 6>{       0,    0,    0,      0,      0,     0},
        std::array<int, 6>{      87,    0,    6,     48,     10,     0},
        std::array<int, 6>{    1021,    4,    0,    120,     38,    22},
        std::array<int, 6>{  131393,    0, 7795,  60032,  15492,     5},
        std::array<int, 6>{ 2046173, 6512,    0, 329464, 200568, 50562}
    },
    std::array<std::array<int, 6>, 5>{
        std::array<int, 6>{       0,    0,    0,      0,      0,     0},
        std::array<int, 6>{      87,    0,    6,     48,     10,     0},
        std::array<int, 6>{    1021,    4,    0,    120,     38,    22},
        std::array<int, 6>{  131393,    0, 7795,  60032,  15492,     5},
        std::array<int, 6>{ 2046173, 6512,    0, 329464, 200568, 50562}
    }
};
std::array<int, 5> maxTestDepths = {5, 4, 5, 4, 4};
std::array<int, 7> maxBenchmarkDepths = {6, 5, 7, 5, 5, 5, 5};
static bool debug = false;

bool isIdentical(std::array<int, 6> a, std::array<int, 6> b)
{
    for (int i = 0; i < 6; i++) if (a[i] != b[i]) return false;
    return true;
}

void printArray(std::array<int, 6> a)
{
    for (int i = 0; i < 5; i++) std::cout << a[i] << ", ";
    std::cout << a[5];
}

void setBenchmarkDebug(bool b) { debug = b; }

void perftTest()
{

    std::cout << "\nTESTING STARTED\n";
    bool passed = true;

    for (int b = 0; b < numPerftTests; b++){
        if (debug) std::cout << "Position " << (b+1) << ":\n";
        for (int depth = 1; depth <= maxTestDepths[b]; depth++){
            Board perftBoard = perftBoards[b];
            std::array<int, 6> results = perftTest(perftBoard, depth);
            std::array<int, 6> expectedResults = expectedOutcomes[b][depth-1];
            bool isCorrect = isIdentical(results, expectedResults);
            if (debug){
                std::cout << "Case: Depth " << depth << " - ";
                std::cout << "\nResults: ";
                printArray(results);
                std::cout << "\nExpected: ";
                printArray(expectedResults);
                std::cout << "\n";
                if (isCorrect) std::cout << "PASS\n";
                else { std::cout << "FAIL\n"; passed = false; }
            }
        }
        if (debug) std::cout << "\n";
    }

    std::cout << "RESULT -";
    if (passed) std::cout << " PASSED\n";
    else std::cout << " FAILED\n";

}

void perftBenchmark()
{
    double totalNPS = 0;
    for (int b = 0; b < numPerftBenchmarks; b++) totalNPS += perftNPS(perftBoards[b], maxBenchmarkDepths[b]);
    double nps = totalNPS / numPerftBenchmarks;
    std::cout << "\nAVERAGE NPS: " << nps << "\n\n";
}