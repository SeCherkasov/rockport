#pragma once

#include "core/original.h"
#include "core/original_data/location.h"
#include "game/protect/original_data/objects.h"

// Thirty constructors of the same eight-dword block, built by a chain of
// multiplications and exclusive ors off one factor picked at run time.
//
// The shape is one function written three times, and the only difference
// between the copies is where the choice comes from: twelve read the cycle
// counter, twelve take the stack pointer, six take the caller's frame
// pointer. Either way only the bottom two bits
// are used, as an index into a pair of four-entry tables that sit next to each
// other in .data. One table gives the factor the chain multiplies by, the
// other the value the first field is set to.
//
// The chain itself is fixed. Three constants are folded in one after another,
// then the result keeps going through the two arguments and through the two
// fields at +0x18 and +0x1C — which are read before they are written, so they
// are older state and not part of what is being constructed here. Each of the
// thirty carries its own three constants and its own pair of tables.
//
// Nothing here decides what the block is for. It has the shape of the key
// block that protect/value.cpp encodes and decodes with — eight dwords, no
// arithmetic that could fail, a factor drawn at run time so that no two runs
// mangle alike — and the resemblance is worth recording, but the two are not
// the same offsets and nothing below assumes they are.
//
// The three constants are stored into the block before the chain overwrites
// them. That is a member initialiser followed by the body, and the stores are
// dead; they are written out because they are what the original does.

namespace nfs::protect {
// The block. Only its size is certain: the last field written is +0x1C and the
// two before the end are read before they are written.
struct MixBlock {
    unsigned slot_00;  // +0x00  from the second table
    unsigned slot_04;  // +0x04
    unsigned slot_08;  // +0x08
    unsigned slot_0c;  // +0x0c
    unsigned slot_10;  // +0x10  the first argument, then folded
    unsigned slot_14;  // +0x14  the second argument, then folded
    unsigned slot_18;  // +0x18  older state, folded in place
    unsigned slot_1c;  // +0x1c  the same
};

// The first two ways the index is drawn. Neither is a random number in any
// useful sense — two bits out of a clock, or out of an address — and neither
// has to be: all four entries of the tables are usable, and the point is
// only that the choice is not the same every run.
struct SeedFromCounter {
    static unsigned Seed() {
        return static_cast<unsigned>(__builtin_ia32_rdtsc());
    }
};

struct SeedFromStack {
    static unsigned Seed() {
        unsigned slot = 0;
        slot = reinterpret_cast<unsigned>(&slot);
        return slot;
    }
};

// The third: the caller's frame pointer, read where the other two read the
// cycle counter and the stack pointer. Six of the thirty do it this way. What
// stands in for it here is this function's own frame address — the original
// reads whatever ebp held on entry, which is the caller's frame, and either is
// an address off the same stack. Two bits of it are all that is used.
struct SeedFromFrame {
    static unsigned Seed() {
        return reinterpret_cast<unsigned>(__builtin_frame_address(0));
    }
};

// 0x0059C790
struct M_59c790 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5630);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5640);
    static constexpr unsigned kFirst = 0x14845085u;
    static constexpr unsigned kSecond = 0x14845081u;
    static constexpr unsigned kThird = 0x14845085u;
};
// 0x0059C840
struct M_59c840 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5650);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5660);
    static constexpr unsigned kFirst = 0x14845085u;
    static constexpr unsigned kSecond = 0x14845081u;
    static constexpr unsigned kThird = 0x44040289u;
};
// 0x005ECAD0
struct M_5ecad0 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5BE8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5BF8);
    static constexpr unsigned kFirst = 0x18005801u;
    static constexpr unsigned kSecond = 0x58084a02u;
    static constexpr unsigned kThird = 0x482c5892u;
};
// 0x005ECC30
struct M_5ecc30 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5C28);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5C38);
    static constexpr unsigned kFirst = 0x18005801u;
    static constexpr unsigned kSecond = 0x58084a02u;
    static constexpr unsigned kThird = 0x58084a06u;
};
// 0x0065EF50
struct M_65ef50 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F8588);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F8598);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x482c4810u;
};
// 0x0065F0B0
struct M_65f0b0 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F85C8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F85D8);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x10804201u;
};
// 0x0065F2C0
struct M_65f2c0 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F8628);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F8638);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x1c20124du;
};
// 0x0065F370
struct M_65f370 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F8648);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F8658);
    static constexpr unsigned kFirst = 0x40a04804u;
    static constexpr unsigned kSecond = 0x40a04800u;
    static constexpr unsigned kThird = 0x1c885007u;
};
// 0x006E1BC0
struct M_6e1bc0 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901964);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901974);
    static constexpr unsigned kFirst = 0x10800a41u;
    static constexpr unsigned kSecond = 0x842c6u;
    static constexpr unsigned kThird = 0x10800a44u;
};
// 0x006E1DE0
struct M_6e1de0 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_009019C4);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_009019D4);
    static constexpr unsigned kFirst = 0x18005041u;
    static constexpr unsigned kSecond = 0x4c285ac2u;
    static constexpr unsigned kThird = 0x18005041u;
};
// 0x007BEC10
struct M_7bec10 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_009061CC);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_009061DC);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x10804204u;
};
// 0x007BEE20
struct M_7bee20 : SeedFromCounter {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F85C8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F85D8);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x1c841202u;
    static constexpr unsigned kThird = 0x10804201u;
};
// 0x005EC970
struct M_5ec970 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5BA8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5BB8);
    static constexpr unsigned kFirst = 0x18005801u;
    static constexpr unsigned kSecond = 0x58084a02u;
    static constexpr unsigned kThird = 0x18005804u;
};
// 0x005ECA20
struct M_5eca20 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5BC8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5BD8);
    static constexpr unsigned kFirst = 0x18005801u;
    static constexpr unsigned kSecond = 0x58084a02u;
    static constexpr unsigned kThird = 0x8244a50u;
};
// 0x0065F000
struct M_65f000 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F85A8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F85B8);
    static constexpr unsigned kFirst = 0x40a04804u;
    static constexpr unsigned kSecond = 0x40a04800u;
    static constexpr unsigned kThird = 0x82c0895u;
};
// 0x0065F210
struct M_65f210 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F8608);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F8618);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x1c841206u;
};
// 0x006E1C80
struct M_6e1c80 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901984);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901994);
    static constexpr unsigned kFirst = 0x40a41004u;
    static constexpr unsigned kSecond = 0x40004802u;
    static constexpr unsigned kThird = 0x40a41004u;
};
// 0x006E1D30
struct M_6e1d30 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_009019A4);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_009019B4);
    static constexpr unsigned kFirst = 0x18005041u;
    static constexpr unsigned kSecond = 0x4c285ac2u;
    static constexpr unsigned kThird = 0x44a450d2u;
};
// 0x006E1F40
struct M_6e1f40 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901A04);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901A14);
    static constexpr unsigned kFirst = 0x10800a41u;
    static constexpr unsigned kSecond = 0x842c6u;
    static constexpr unsigned kThird = 0x10800a41u;
};
// 0x006E1FF0
struct M_6e1ff0 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901A24);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901A34);
    static constexpr unsigned kFirst = 0x40a41004u;
    static constexpr unsigned kSecond = 0x40004802u;
    static constexpr unsigned kThird = 0x180410c8u;
};
// 0x006E20A0
struct M_6e20a0 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901A44);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901A54);
    static constexpr unsigned kFirst = 0x18005041u;
    static constexpr unsigned kSecond = 0x4c285ac2u;
    static constexpr unsigned kThird = 0x4c285ac6u;
};
// 0x006E2150
struct M_6e2150 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901A64);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901A74);
    static constexpr unsigned kFirst = 0x10800a41u;
    static constexpr unsigned kSecond = 0x842c6u;
    static constexpr unsigned kThird = 0x4ca4488du;
};
// 0x007BECC0
struct M_7becc0 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_009061EC);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_009061FC);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x4804424au;
};
// 0x007BED70
struct M_7bed70 : SeedFromStack {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_0090620C);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_0090621C);
    static constexpr unsigned kFirst = 0x10804201u;
    static constexpr unsigned kSecond = 0x10804205u;
    static constexpr unsigned kThird = 0x14205052u;
};

// 0x0059C6E0
struct M_59c6e0 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5610);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5620);
    static constexpr unsigned kFirst = 0x14845085u;
    static constexpr unsigned kSecond = 0x14845081u;
    static constexpr unsigned kThird = 0x14845080u;
};
// 0x005ECB80
struct M_5ecb80 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F5C08);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F5C18);
    static constexpr unsigned kFirst = 0x18005801u;
    static constexpr unsigned kSecond = 0x58084a02u;
    static constexpr unsigned kThird = 0x18005801u;
};
// 0x0065F160
struct M_65f160 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F85E8);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F85F8);
    static constexpr unsigned kFirst = 0x40a04804u;
    static constexpr unsigned kSecond = 0x40a04800u;
    static constexpr unsigned kThird = 0x40a04804u;
};
// 0x0065F420
struct M_65f420 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_008F8668);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_008F8678);
    static constexpr unsigned kFirst = 0x40a04804u;
    static constexpr unsigned kSecond = 0x40a04800u;
    static constexpr unsigned kThird = 0x44840888u;
};
// 0x006E1B10
struct M_6e1b10 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_00901944);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_00901954);
    static constexpr unsigned kFirst = 0x40a41004u;
    static constexpr unsigned kSecond = 0x40004802u;
    static constexpr unsigned kThird = 0x50241253u;
};
// 0x006E1E90
struct M_6e1e90 : SeedFromFrame {
    static constexpr auto kFactors = NFS_COPY_LOCATION(data_009019E4);
    static constexpr auto kSeeds = NFS_COPY_LOCATION(data_009019F4);
    static constexpr unsigned kFirst = 0x10800a41u;
    static constexpr unsigned kSecond = 0x842c6u;
    static constexpr unsigned kThird = 0x1c8c5ad6u;
};

template <class T>
MixBlock* NFS_THISCALL MixConstruct(MixBlock* self, const unsigned* first,
                                    const unsigned* second) {
    const auto* const factors = reinterpret_cast<const unsigned*>(T::kFactors.Address());
    const auto* const seeds = reinterpret_cast<const unsigned*>(T::kSeeds.Address());

    const unsigned index = T::Seed() & 3;
    const unsigned factor = factors[index];

    self->slot_00 = seeds[index];
    self->slot_04 = T::kFirst;
    self->slot_08 = T::kSecond;
    self->slot_0c = T::kThird;
    self->slot_10 = *first;
    self->slot_14 = *second;

    unsigned chain = factor * factor ^ T::kFirst;
    self->slot_04 = chain;
    chain = chain * factor ^ T::kSecond;
    self->slot_08 = chain;
    chain = chain * factor ^ T::kThird;
    self->slot_0c = chain;

    chain *= factor;
    self->slot_10 ^= chain;
    chain = self->slot_10 * factor;
    self->slot_14 ^= chain;
    // The last two fields are read before they are written. They are older
    // state, not part of what is being constructed, and where the caller is
    // ours the block it declares is genuinely uninitialised at this point.
    // GCC is right about that and the original does it anyway.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
    chain = self->slot_14 * factor;
    self->slot_18 ^= chain;
    chain = self->slot_18 * factor;
    self->slot_1c ^= chain;
#pragma GCC diagnostic pop

    return self;
}

}  // namespace nfs::protect
