#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083B8A0 -- the scanner: text, where the numbers go, how many bytes that
// is, and the format. Answers how many bytes it filled. cdecl, four words.
using ScanFn = int(const char* text, int* fields, int size, const char* format);

// 0x00460DD0 -- ours, nfs::str::CompareNoCase. cdecl, two words.
using CompareFn = int(const char* left, const char* right);

constexpr unsigned kScan = 0x0083b8a0u;
constexpr unsigned kCompare = 0x00460dd0u;
constexpr auto kFormat = NFS_DATA_LOCATION(longListFilterFormat);

// ds:0x00890968 is 0.0f, ds:0x00891214 is 4294967296.0f and ds:0x00890FC8 is
// 100.0f. All three are read out of the image rather than written as literals.
long double Zero() { return Global<const float>(NFS_AT(sharedFloatZero)); }
long double Hundred() { return Global<const float>(NFS_AT(earlySharedFloatHundred)); }

// `fild` on the signed word, and the wrap put back when the word was negative.
long double Unsigned(int value) {
    long double wide = value;
    if (value < 0) {
        wide += Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    return wide;
}

long double Share(int part, int total) {
    if (total == 0) {
        return Zero();
    }
    return Unsigned(part) / Unsigned(total);
}

// 0x0051489E. The three-way answer the two quotients get, unordered included.
int Order(long double left, long double right) {
    if (left > right) {
        return 1;
    }
    if (left == right) {
        return 0;
    }
    return -1;
}

}  // namespace

// Borrow both encoded rows for the whole comparison. Both zero-filled seven-
// word scratch buffers survive the two scans and every selected calculation.
// No row layout or allocation extent is introduced by this operation context.
struct OnlineRankingBoard::RowComparison {
    int column;
    const void* left;
    const void* right;
    bool asWritten;
    int first[7];
    int second[7];

    RowComparison(int column, const void* left, const void* right)
        : column(column), left(left), right(right),
          asWritten((static_cast<unsigned>(column) >> 31) != 0) {}

    void DecodeCounters();
    int CompareColumn();
};

void OnlineRankingBoard::RowComparison::DecodeCounters() {
    second[0] = 0;
    second[1] = 0;
    second[2] = 0;
    second[3] = 0;
    second[4] = 0;
    second[5] = 0;
    second[6] = 0;
    first[0] = 0;
    first[1] = 0;
    first[2] = 0;
    first[3] = 0;
    first[4] = 0;
    first[5] = 0;
    first[6] = 0;

    ::nfs::CodeAt<ScanFn>(kScan)(
        static_cast<const char*>(left) + 0x1c, first, 0x1c,
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kFormat)));
    ::nfs::CodeAt<ScanFn>(kScan)(
        static_cast<const char*>(right) + 0x1c, second, 0x1c,
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kFormat)));

}

int OnlineRankingBoard::RowComparison::CompareColumn() {
    const int secondTotal = second[1] + second[2];
    const int firstTotal = first[1] + first[2];

    int answer = 0;
    switch (static_cast<unsigned>(column) & 0xfffffffu) {
        case 0:
            answer = *reinterpret_cast<const int*>(
                         static_cast<const unsigned char*>(left) + 0x4) -
                     *reinterpret_cast<const int*>(
                         static_cast<const unsigned char*>(right) + 0x4);
            break;
        case 1:
            answer = ::nfs::CodeAt<CompareFn>(kCompare)(
                static_cast<const char*>(left) + 0xc,
                static_cast<const char*>(right) + 0xc);
            break;
        case 2:
            answer = Order(Share(first[1], firstTotal) * Hundred(),
                           Share(second[1], secondTotal) * Hundred());
            break;
        case 3:
            answer = first[4] - second[4];
            break;
        case 4:
            answer = Order(Share(first[6], firstTotal),
                           Share(second[6], secondTotal));
            break;
        case 5:
            answer = first[6] - second[6];
            break;
        case 6:
            answer = Order(Share(first[3], firstTotal) * Hundred(),
                           Share(second[3], secondTotal) * Hundred());
            break;
        case 7:
            answer = firstTotal - secondTotal;
            break;
        case 8:
            answer = first[1] - second[1];
            break;
        case 9:
            answer = first[2] - second[2];
            break;
        default:
            return 0;
    }

    return asWritten ? answer : -answer;
}

// Native 0x514600: cdecl4, unread first word, full signed int, bare RET.
// The board publishes this comparator with its sort word; the owner argument
// remains unread. Parsing and comparison share one operation-owned scratch.
int OnlineRankingBoard::CompareRows([[maybe_unused]] void* owner, int column,
                                     const void* left, const void* right) {
    RowComparison comparison(column, left, right);
    comparison.DecodeCounters();
    return comparison.CompareColumn();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00514600, nfs::frontend::OnlineRankingBoard::CompareRows);
NFS_DIAGNOSTIC_CODE(0x00514600, nfs::frontend::OnlineRankingBoard::CompareRows);
