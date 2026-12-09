#include "game/car/render/car_part_name_resolver.h"
#include "game/car/parts/carpart.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupEbb03e66_74d070(const void* self);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) PartNameSource {
    unsigned char unk_00[6];
    volatile unsigned char seedKind;
    volatile unsigned char seedIndex;
    unsigned char unk_08[4];
    volatile unsigned short descriptorIndex;
};
static_assert(offsetof(PartNameSource, seedKind) == 6);
static_assert(offsetof(PartNameSource, seedIndex) == 7);
static_assert(offsetof(PartNameSource, descriptorIndex) == 12);

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile CarPartNameWord*>(address);
}

unsigned SelectSeed(const CarPart* part, const volatile PartNameSource& source) {
    const unsigned char kind = source.seedKind;
    if (kind == 0) {
        return 0xffffffffu;
    }
    if (kind == 1) {
        const unsigned index = source.seedIndex;
        const unsigned table = ReadWord(NFS_AT(bss_009B09C4));
        return ReadWord(table + index * 4u);
    }
    return reinterpret_cast<unsigned>(
        ::nfs::frontend::LookupEbb03e66_74d070(part));
}

unsigned __attribute__((noipa, used)) ResolvePartArguments(
    const CarPart* part, const volatile CarPartNameArguments* incoming) {
    return CarPartNameResolver::ResolvePart(part, *incoming);
}
unsigned __attribute__((noipa, used)) ResolveDescriptorArguments(
    CarPartNameDescriptor* descriptor, volatile CarDescriptorNameArguments* incoming) {
    return CarPartNameResolver::ResolveDescriptor(descriptor, *incoming);
}
}  // namespace

unsigned CarPartNameResolver::ResolvePart(
    const CarPart* part, const volatile CarPartNameArguments& incoming) {
    const auto& source = *reinterpret_cast<const volatile PartNameSource*>(part);
    const unsigned short index = source.descriptorIndex;
    if (index == 0xffffu) {
        return 0;
    }
    const unsigned tables = ReadWord(NFS_AT(bss_009B09D4));
    const unsigned descriptors = ReadWord(tables + 0x2cu);
    auto* descriptor = reinterpret_cast<CarPartNameDescriptor*>(
        descriptors + static_cast<unsigned>(index) * sizeof(CarPartNameDescriptor));
    // Native holds ESI across the seed callback, even if source storage changes.
    __asm__ __volatile__("" : "+r"(descriptor) : : "memory");
    const unsigned seed = SelectSeed(part, source);
    // The original reads column, then row, after the optional seed callback.
    const unsigned column = incoming.column;
    const unsigned row = incoming.row;
    return FromDescriptor(descriptor, seed, row, column);
}

unsigned CarPartNameResolver::ResolveDescriptor(
    CarPartNameDescriptor* descriptor, volatile CarDescriptorNameArguments& incoming) {
    const unsigned row = incoming.row;
    const unsigned column = incoming.column;
    // Native permits wrapped row/column arithmetic beyond this first-row view.
    unsigned cell = reinterpret_cast<unsigned>(descriptor) + 4u +
                    (column + row * 5u) * 4u;
    const unsigned raw = ReadWord(cell);
    if (raw == 0xffffffffu) {
        return 0;
    }
    if (descriptor->hashNames == 0) {
        return raw;
    }
    const unsigned short tag = descriptor->prefixTag;
    unsigned hash = incoming.seed;
    // Native uses the low three bytes of its original row word as suffix scratch;
    // keep the fourth byte and the exact address seen by the final hash call.
    auto* suffix = reinterpret_cast<volatile unsigned char*>(&incoming.row);
    suffix[0] = '_';
    suffix[1] = static_cast<unsigned char>(column + 0x41u);
    suffix[2] = 0;
    __asm__ __volatile__("" : "+r"(cell) : : "memory");
    if (tag != 0xffffu) {
        const unsigned tables = ReadWord(NFS_AT(bss_009B09D4));
        const unsigned prefixes = ReadWord(tables + 0x0cu);
        hash = ::nfs::str::HashSeeded(
            reinterpret_cast<const char*>(prefixes + static_cast<unsigned>(tag) * 4u), hash);
    }
    hash = ::nfs::str::HashSeeded(reinterpret_cast<const char*>(ReadWord(cell)), hash);
    return ::nfs::str::HashSeeded(
        reinterpret_cast<const char*>(const_cast<unsigned char*>(suffix)), hash);
}

// Borrow the caller's physical argument cells. ForPart reads them after the
// seed callback; FromDescriptor also exposes its original row scratch word.
unsigned __attribute__((naked)) NFS_THISCALL CarPartNameResolver::ForPart(
    const CarPart*, unsigned, unsigned) {
    __asm__ __volatile__(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&ResolvePartArguments) : "memory");
}
unsigned __attribute__((naked)) NFS_THISCALL CarPartNameResolver::FromDescriptor(
    CarPartNameDescriptor*, unsigned, unsigned, unsigned) {
    __asm__ __volatile__(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : "i"(&ResolveDescriptorArguments) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x007397d0, nfs::car::CarPartNameResolver::FromDescriptor);
NFS_DIAGNOSTIC_CODE(0x007397d0, nfs::car::CarPartNameResolver::FromDescriptor);
NFS_BIND_CODE(0x00751540, nfs::car::CarPartNameResolver::ForPart);
NFS_DIAGNOSTIC_CODE(0x00751540, nfs::car::CarPartNameResolver::ForPart);
