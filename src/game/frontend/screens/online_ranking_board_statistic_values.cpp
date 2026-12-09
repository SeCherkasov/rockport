#include "game/frontend/language/package_text.h"
#include "game/text/percent_text.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* TableForMode_57e680();

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// This existing memory barrier is the percentage operation's F32 boundary.
// Other statistic calculations retain their distinct wide expressions.
inline float NarrowToFloat(long double value) {
    float narrowed = static_cast<float>(value);
    __asm__("" : "+m"(narrowed));
    return narrowed;
}
}  // namespace

// Unsigned sum wraps before division; preserve the explicit binary32 roundtrip
// before truncation. Keep mode lookup in the original printf argument expression.
void NFS_THISCALL OnlineRankingBoard::PublishPercentage(
    Class_0089F044* self, unsigned key, void* counters) {
    float percent = 0.0f;
    const unsigned first = At<unsigned>(counters, 4);
    const unsigned total = At<unsigned>(counters, 8) + first;
    if (total != 0) {
        percent = NarrowToFloat(static_cast<long double>(first) /
                                static_cast<long double>(total) * 100.0f);
    }
    ::nfs::frontend::FormatPackageText(
        self->field_10, key,
        ::nfs::text::IntegerWithSuffixFormat(),
        static_cast<int>(percent), ::nfs::frontend::TableForMode_57e680());
}

// The count remains an unsigned DWORD in the variadic packet, even with "%d".
void NFS_THISCALL OnlineRankingBoard::PublishCount(
    Class_0089F044* self, unsigned key, unsigned value) {
    ::nfs::frontend::FormatPackageText(
        self->field_10, key,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), value);
}

// The quotient stays wide through truncation; there is no binary32 spill here.
void NFS_THISCALL OnlineRankingBoard::PublishAverage(
    Class_0089F044* self, unsigned key, void* counters) {
    long double value = 0.0L;
    const unsigned total =
        At<unsigned>(counters, 8) + At<unsigned>(counters, 4);
    if (total != 0) {
        value = static_cast<long double>(At<unsigned>(counters, 0x18)) /
                static_cast<long double>(total);
    }
    ::nfs::frontend::FormatPackageText(
        self->field_10, key,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        static_cast<int>(value));
}

// Keep the zero-denominator branch and the wide product before truncation.
void NFS_THISCALL OnlineRankingBoard::PublishShare(
    Class_0089F044* self, unsigned key, void* counters) {
    long double value = 0.0L;
    const unsigned total =
        At<unsigned>(counters, 8) + At<unsigned>(counters, 4);
    if (total != 0) {
        value = static_cast<long double>(At<unsigned>(counters, 0x0c)) /
                static_cast<long double>(total) * 100.0f;
    }
    ::nfs::frontend::FormatPackageText(
        self->field_10, key,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        static_cast<int>(value));
}

// Read the current unit byte before scaling; keep both factors as float literals
// and the whole product wide until the signed integer conversion.
void NFS_THISCALL OnlineRankingBoard::PublishSpeed(
    Class_0089F044* self, unsigned key, int value) {
    const unsigned char units =
        At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x3b);
    long double scaled = static_cast<long double>(value) * 0.001f;
    scaled *= (units == 1) ? 3.6f : 2.237f;
    ::nfs::frontend::FormatPackageText(
        self->field_10, key,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        static_cast<int>(scaled));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00541e00, nfs::frontend::OnlineRankingBoard::PublishPercentage);
NFS_DIAGNOSTIC_CODE(0x00541e00, nfs::frontend::OnlineRankingBoard::PublishPercentage);
NFS_BIND_CODE(0x00541e80, nfs::frontend::OnlineRankingBoard::PublishCount);
NFS_DIAGNOSTIC_CODE(0x00541e80, nfs::frontend::OnlineRankingBoard::PublishCount);
NFS_BIND_CODE(0x00541ea0, nfs::frontend::OnlineRankingBoard::PublishAverage);
NFS_DIAGNOSTIC_CODE(0x00541ea0, nfs::frontend::OnlineRankingBoard::PublishAverage);
NFS_BIND_CODE(0x00541f00, nfs::frontend::OnlineRankingBoard::PublishShare);
NFS_DIAGNOSTIC_CODE(0x00541f00, nfs::frontend::OnlineRankingBoard::PublishShare);
NFS_BIND_CODE(0x00541ff0, nfs::frontend::OnlineRankingBoard::PublishSpeed);
NFS_DIAGNOSTIC_CODE(0x00541ff0, nfs::frontend::OnlineRankingBoard::PublishSpeed);
