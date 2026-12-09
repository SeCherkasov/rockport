#include "game/containers/pair_range.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
int PairRange::Distance(const void* first, const void* last) {
    const unsigned delta = reinterpret_cast<unsigned>(first) -
                           reinterpret_cast<unsigned>(last);
    return __builtin_bit_cast(int, delta) >> 3;
}

namespace {
using AliasedWord [[gnu::may_alias]] = unsigned;

// Exact native entry for callers that observe the scratch registers or pass
// storage overlapping an argument cell. The second pointer is captured before
// publishing first; its pointee is read only after that store.
template <unsigned Identity>
__attribute__((naked, noipa))
PairWords* NFS_THISCALL InitializeNativePair(PairWords*, const void*, const void*) {
    asm volatile(
        "movl %%ecx,%%eax\n\tmovl 4(%%esp),%%ecx\n\tmovl (%%ecx),%%edx\n\t"
        "movl 8(%%esp),%%ecx\n\tmovl %%edx,(%%eax)\n\tmovl (%%ecx),%%edx\n\t"
        "movl %%edx,%c[second](%%eax)\n\tret $8"
        : : [second] "i"(offsetof(PairWords, second)) : "memory");
}

void PublishPair(unsigned sourceAddress, unsigned destinationAddress) {
    const auto* source = reinterpret_cast<const PairWords*>(sourceAddress);
    auto* destination = reinterpret_cast<PairWords*>(destinationAddress);
    destination->first = source->first;
    // This load follows the first publication, including overlapping records.
    destination->second = source->second;
}

template <bool CheckDestination>
void* CopyRange(const void* first, const void* last, void* destination) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    while (source != end) {
        if constexpr (CheckDestination) {
            if (output != 0u) {
                PublishPair(source, output);
            }
        } else {
            PublishPair(source, output);
        }
        source += 8u;
        output += 8u;
    }
    return reinterpret_cast<void*>(output);
}
}  // namespace

void PairWords::InitializeFrom(const void* firstWord, const void* secondWord) {
    first = *static_cast<const volatile AliasedWord*>(firstWord);
    second = *static_cast<const volatile AliasedWord*>(secondWord);
}

void* PairRange::CopyForward(const void* first, const void* last,
                              void* destination) {
    return CopyRange<true>(first, last, destination);
}

void* PairRange::CopyForwardUnchecked(const void* first, const void* last,
                                       void* destination) {
    return CopyRange<false>(first, last, destination);
}

void* PairRange::MoveBackward(const void* first, const void* last,
                               void* destinationEnd) {
    const unsigned begin = reinterpret_cast<unsigned>(first);
    unsigned source = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destinationEnd);
    while (source != begin) {
        source -= 8u;
        output -= 8u;
        PublishPair(source, output);
    }
    return reinterpret_cast<void*>(output);
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x00453540, nfs::containers::InitializeNativePair<0x00453540>);
NFS_DIAGNOSTIC_CODE(0x00453540, nfs::containers::InitializeNativePair<0x00453540>);
NFS_BIND_CODE(0x004b82c0, nfs::containers::InitializeNativePair<0x004b82c0>);
NFS_DIAGNOSTIC_CODE(0x004b82c0, nfs::containers::InitializeNativePair<0x004b82c0>);
NFS_BIND_CODE(0x004e4c70, nfs::containers::InitializeNativePair<0x004e4c70>);
NFS_DIAGNOSTIC_CODE(0x004e4c70, nfs::containers::InitializeNativePair<0x004e4c70>);
NFS_BIND_CODE(0x00500110, nfs::containers::InitializeNativePair<0x00500110>);
NFS_DIAGNOSTIC_CODE(0x00500110, nfs::containers::InitializeNativePair<0x00500110>);
NFS_BIND_CODE(0x00500150, nfs::containers::InitializeNativePair<0x00500150>);
NFS_DIAGNOSTIC_CODE(0x00500150, nfs::containers::InitializeNativePair<0x00500150>);
NFS_BIND_CODE(0x00577770, nfs::containers::InitializeNativePair<0x00577770>);
NFS_DIAGNOSTIC_CODE(0x00577770, nfs::containers::InitializeNativePair<0x00577770>);
NFS_BIND_CODE(0x005777a0, nfs::containers::InitializeNativePair<0x005777a0>);
NFS_DIAGNOSTIC_CODE(0x005777a0, nfs::containers::InitializeNativePair<0x005777a0>);
NFS_BIND_CODE(0x005cde20, nfs::containers::InitializeNativePair<0x005cde20>);
NFS_DIAGNOSTIC_CODE(0x005cde20, nfs::containers::InitializeNativePair<0x005cde20>);
NFS_BIND_CODE(0x005cde40, nfs::containers::InitializeNativePair<0x005cde40>);
NFS_DIAGNOSTIC_CODE(0x005cde40, nfs::containers::InitializeNativePair<0x005cde40>);
NFS_BIND_CODE(0x005cde60, nfs::containers::InitializeNativePair<0x005cde60>);
NFS_DIAGNOSTIC_CODE(0x005cde60, nfs::containers::InitializeNativePair<0x005cde60>);
NFS_BIND_CODE(0x005df370, nfs::containers::InitializeNativePair<0x005df370>);
NFS_DIAGNOSTIC_CODE(0x005df370, nfs::containers::InitializeNativePair<0x005df370>);
NFS_BIND_CODE(0x005df400, nfs::containers::InitializeNativePair<0x005df400>);
NFS_DIAGNOSTIC_CODE(0x005df400, nfs::containers::InitializeNativePair<0x005df400>);
NFS_BIND_CODE(0x005e2170, nfs::containers::InitializeNativePair<0x005e2170>);
NFS_DIAGNOSTIC_CODE(0x005e2170, nfs::containers::InitializeNativePair<0x005e2170>);
NFS_BIND_CODE(0x005e2190, nfs::containers::InitializeNativePair<0x005e2190>);
NFS_DIAGNOSTIC_CODE(0x005e2190, nfs::containers::InitializeNativePair<0x005e2190>);
NFS_BIND_CODE(0x00608ac0, nfs::containers::InitializeNativePair<0x00608ac0>);
NFS_DIAGNOSTIC_CODE(0x00608ac0, nfs::containers::InitializeNativePair<0x00608ac0>);
NFS_BIND_CODE(0x006291f0, nfs::containers::InitializeNativePair<0x006291f0>);
NFS_DIAGNOSTIC_CODE(0x006291f0, nfs::containers::InitializeNativePair<0x006291f0>);
NFS_BIND_CODE(0x006296f0, nfs::containers::InitializeNativePair<0x006296f0>);
NFS_DIAGNOSTIC_CODE(0x006296f0, nfs::containers::InitializeNativePair<0x006296f0>);
NFS_BIND_CODE(0x00654ce0, nfs::containers::InitializeNativePair<0x00654ce0>);
NFS_DIAGNOSTIC_CODE(0x00654ce0, nfs::containers::InitializeNativePair<0x00654ce0>);
NFS_BIND_CODE(0x0066d830, nfs::containers::InitializeNativePair<0x0066d830>);
NFS_DIAGNOSTIC_CODE(0x0066d830, nfs::containers::InitializeNativePair<0x0066d830>);
NFS_BIND_CODE(0x0066d880, nfs::containers::InitializeNativePair<0x0066d880>);
NFS_DIAGNOSTIC_CODE(0x0066d880, nfs::containers::InitializeNativePair<0x0066d880>);
NFS_BIND_CODE(0x0066da60, nfs::containers::InitializeNativePair<0x0066da60>);
NFS_DIAGNOSTIC_CODE(0x0066da60, nfs::containers::InitializeNativePair<0x0066da60>);
NFS_BIND_CODE(0x0066f5c0, nfs::containers::InitializeNativePair<0x0066f5c0>);
NFS_DIAGNOSTIC_CODE(0x0066f5c0, nfs::containers::InitializeNativePair<0x0066f5c0>);
NFS_BIND_CODE(0x0066f720, nfs::containers::InitializeNativePair<0x0066f720>);
NFS_DIAGNOSTIC_CODE(0x0066f720, nfs::containers::InitializeNativePair<0x0066f720>);
NFS_BIND_CODE(0x00695290, nfs::containers::InitializeNativePair<0x00695290>);
NFS_DIAGNOSTIC_CODE(0x00695290, nfs::containers::InitializeNativePair<0x00695290>);
NFS_BIND_CODE(0x00695c70, nfs::containers::InitializeNativePair<0x00695c70>);
NFS_DIAGNOSTIC_CODE(0x00695c70, nfs::containers::InitializeNativePair<0x00695c70>);
NFS_BIND_CODE(0x006cec80, nfs::containers::InitializeNativePair<0x006cec80>);
NFS_DIAGNOSTIC_CODE(0x006cec80, nfs::containers::InitializeNativePair<0x006cec80>);
NFS_BIND_CODE(0x006eb430, nfs::containers::InitializeNativePair<0x006eb430>);
NFS_DIAGNOSTIC_CODE(0x006eb430, nfs::containers::InitializeNativePair<0x006eb430>);
NFS_BIND_CODE(0x00703cd0, nfs::containers::InitializeNativePair<0x00703cd0>);
NFS_DIAGNOSTIC_CODE(0x00703cd0, nfs::containers::InitializeNativePair<0x00703cd0>);
NFS_BIND_CODE(0x00703cf0, nfs::containers::InitializeNativePair<0x00703cf0>);
NFS_DIAGNOSTIC_CODE(0x00703cf0, nfs::containers::InitializeNativePair<0x00703cf0>);
NFS_BIND_CODE(0x00703d10, nfs::containers::InitializeNativePair<0x00703d10>);
NFS_DIAGNOSTIC_CODE(0x00703d10, nfs::containers::InitializeNativePair<0x00703d10>);
NFS_BIND_CODE(0x00726270, nfs::containers::InitializeNativePair<0x00726270>);
NFS_DIAGNOSTIC_CODE(0x00726270, nfs::containers::InitializeNativePair<0x00726270>);
NFS_BIND_CODE(0x00726570, nfs::containers::InitializeNativePair<0x00726570>);
NFS_DIAGNOSTIC_CODE(0x00726570, nfs::containers::InitializeNativePair<0x00726570>);
NFS_BIND_CODE(0x0073ec60, nfs::containers::InitializeNativePair<0x0073ec60>);
NFS_DIAGNOSTIC_CODE(0x0073ec60, nfs::containers::InitializeNativePair<0x0073ec60>);
NFS_BIND_CODE(0x0076a120, nfs::containers::InitializeNativePair<0x0076a120>);
NFS_DIAGNOSTIC_CODE(0x0076a120, nfs::containers::InitializeNativePair<0x0076a120>);
NFS_BIND_CODE(0x0076a390, nfs::containers::InitializeNativePair<0x0076a390>);
NFS_DIAGNOSTIC_CODE(0x0076a390, nfs::containers::InitializeNativePair<0x0076a390>);
NFS_BIND_CODE(0x0076a870, nfs::containers::InitializeNativePair<0x0076a870>);
NFS_DIAGNOSTIC_CODE(0x0076a870, nfs::containers::InitializeNativePair<0x0076a870>);
NFS_BIND_CODE(0x0078f4b0, nfs::containers::InitializeNativePair<0x0078f4b0>);
NFS_DIAGNOSTIC_CODE(0x0078f4b0, nfs::containers::InitializeNativePair<0x0078f4b0>);
