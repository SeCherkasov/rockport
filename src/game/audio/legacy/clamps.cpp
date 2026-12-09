#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x004AD8A0 and two copies. Ten signed settings arrive on the stack, each is
// clamped into a range of its own and written into the object at +0x04..+0x28,
// and the block is then offered to 0x00831A8A. That call answers with a
// negative number when it would not take it; the original pokes the owner at
// `Owner` with `Token` through 0x0083198B and offers the very same block a
// second time, this time without looking at the answer.
//
// The object itself is what comes back -- all three call sites in 0x004C7A00
// test the result against zero the instruction after the call, and the branch
// they skip is `xor eax,eax`.
//
// The three copies differ in exactly two numbers, the owner and the token; the
// ten limits and everything else are the same byte for byte. That was checked
// instruction by instruction, with the branch targets (which are relative and
// so differ by construction) set aside.

namespace nfs::audio {
namespace {

// The original writes the clamp with a pair of branches rather than a pair of
// conditional moves, and the lower bound is a plain `test eax,eax; jge`, so
// the comparison is signed on both ends.
int Clamp(int value, int limit) {
    if (value < 0) {
        return 0;
    }
    return value > limit ? limit : value;
}

// Both are still the game's. The first is cdecl and takes the owner, the
// block and the object; the second is a thiscall on the owner.
using SubmitFn = int(unsigned owner, const int* block, void* self);
using PokeFn = void NFS_THISCALL(void* owner, unsigned token);

}  // namespace

template <auto Owner, auto Token>
void* NFS_THISCALL ClampSettings(void* self, int a0, int a1, int a2, int a3,
                                 int a4, int a5, int a6, int a7, int a8,
                                 int a9) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0x10);
    block[1] = Clamp(a1, 0x3ff);
    block[2] = Clamp(a2, 0x7fff);
    block[3] = Clamp(a3, 0x2000);
    block[4] = Clamp(a4, 0x10000);
    block[5] = Clamp(a5, 0xfa0);
    block[6] = Clamp(a6, 0x7fff);
    block[7] = Clamp(a7, 0x7fff);
    block[8] = Clamp(a8, 0x61a8);
    block[9] = Clamp(a9, 0x61a8);

    if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self) < 0) {
        ::nfs::CodeAt<PokeFn>(0x0083198bu)(reinterpret_cast<void*>(Owner.Address()), Token.Address());
        ::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self);
    }
    return self;
}

// 0x004D4890 and 0x004AC520, two more copies each: the same form with a
// shorter list of settings. Nine of them land at +0x04..+0x24 (`ret 0x24`) in
// the first group and four at +0x04..+0x10 (`ret 0x10`) in the second; the
// submit call, the retry through the owner and the closing `mov eax,esi` are
// instruction for instruction what the ten-setting form above does.
//
// Unlike that form, the copies here do not share their limits -- five of the
// nine differ across the first group and the first of the four differs in the
// second -- so the limits are template parameters and not literals in the body.
//
// The polarity of both branches was read again in all six copies, because a
// flipped one here would cost a day of bisecting. The low end is
// `test eax,eax; jge` taken before anything touches the flags (`push`/`mov`
// leave them alone), and the branch it skips is `xor eax,eax`: a negative
// argument becomes zero, never the limit. The high end is `cmp eax,LIMIT; jle`
// skipping `mov eax,LIMIT`: the limit is an inclusive upper bound. No copy
// uses `jg` or `jl`, and the counts of `jge`, `jle` and `xor eax,eax` match
// the number of settings in every one of them.
//
// Both callees are still the game's -- neither 0x00831A8A nor 0x0083198B is
// replaced by us -- so both go through OriginalAt, exactly as above.

template <auto Owner, auto Token, int L0, int L1, int L2, int L3,
          int L4, int L5, int L6, int L7, int L8>
void* NFS_THISCALL ClampSettings9(void* self, int a0, int a1, int a2, int a3,
                                  int a4, int a5, int a6, int a7, int a8) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, L0);
    block[1] = Clamp(a1, L1);
    block[2] = Clamp(a2, L2);
    block[3] = Clamp(a3, L3);
    block[4] = Clamp(a4, L4);
    block[5] = Clamp(a5, L5);
    block[6] = Clamp(a6, L6);
    block[7] = Clamp(a7, L7);
    block[8] = Clamp(a8, L8);

    if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self) < 0) {
        ::nfs::CodeAt<PokeFn>(0x0083198bu)(reinterpret_cast<void*>(Owner.Address()), Token.Address());
        ::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self);
    }
    return self;
}

template <auto Owner, auto Token, int L0, int L1, int L2, int L3>
void* NFS_THISCALL ClampSettings4(void* self, int a0, int a1, int a2, int a3) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, L0);
    block[1] = Clamp(a1, L1);
    block[2] = Clamp(a2, L2);
    block[3] = Clamp(a3, L3);

    if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self) < 0) {
        ::nfs::CodeAt<PokeFn>(0x0083198bu)(reinterpret_cast<void*>(Owner.Address()), Token.Address());
        ::nfs::CodeAt<SubmitFn>(0x00831a8au)(Owner.Address(), block, self);
    }
    return self;
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x004ad8a0, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_00914854), NFS_COPY_LOCATION(data_008F0340)>);
NFS_DIAGNOSTIC_CODE(0x004ad8a0, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_00914854), NFS_COPY_LOCATION(data_008F0340)>);
NFS_BIND_CODE(0x004adc30, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_009148AC), NFS_COPY_LOCATION(data_008F0348)>);
NFS_DIAGNOSTIC_CODE(0x004adc30, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_009148AC), NFS_COPY_LOCATION(data_008F0348)>);
NFS_BIND_CODE(0x004adfc0, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_009148B4), NFS_COPY_LOCATION(data_008F0350)>);
NFS_DIAGNOSTIC_CODE(0x004adfc0, nfs::audio::ClampSettings<NFS_COPY_LOCATION(bss_009148B4), NFS_COPY_LOCATION(data_008F0350)>);
NFS_BIND_CODE(0x004d4890, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_00914924), NFS_COPY_LOCATION(data_008F0288),
                                                   0x32, 0x7fff, 0x4000,
                                                   0xffff, 0x2, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_DIAGNOSTIC_CODE(0x004d4890, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_00914924), NFS_COPY_LOCATION(data_008F0288),
                                                   0x32, 0x7fff, 0x4000,
                                                   0xffff, 0x2, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_BIND_CODE(0x004d67c0, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_0091480C), NFS_COPY_LOCATION(data_008F02D8),
                                                   0x2, 0x7fff, 0xffff,
                                                   0x1, 0x4000, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_DIAGNOSTIC_CODE(0x004d67c0, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_0091480C), NFS_COPY_LOCATION(data_008F02D8),
                                                   0x2, 0x7fff, 0xffff,
                                                   0x1, 0x4000, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_BIND_CODE(0x004d8470, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_00914A28), NFS_COPY_LOCATION(data_008F0338),
                                                   0x7fff, 0x2328, 0xffff,
                                                   0x10, 0x7f, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_DIAGNOSTIC_CODE(0x004d8470, nfs::audio::ClampSettings9<NFS_COPY_LOCATION(bss_00914A28), NFS_COPY_LOCATION(data_008F0338),
                                                   0x7fff, 0x2328, 0xffff,
                                                   0x10, 0x7f, 0x61a8,
                                                   0x61a8, 0x7fff, 0x7fff>);
NFS_BIND_CODE(0x004ac520, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_00914884), NFS_COPY_LOCATION(data_008F02B8),
                                                   0x7d0, 0x7fff, 0x1fff,
                                                   0xffff>);
NFS_DIAGNOSTIC_CODE(0x004ac520, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_00914884), NFS_COPY_LOCATION(data_008F02B8),
                                                   0x7d0, 0x7fff, 0x1fff,
                                                   0xffff>);
NFS_BIND_CODE(0x004ac6e0, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_0091493C), NFS_COPY_LOCATION(data_008F02C0),
                                                   0x7d0, 0x7fff, 0x1fff,
                                                   0xffff>);
NFS_DIAGNOSTIC_CODE(0x004ac6e0, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_0091493C), NFS_COPY_LOCATION(data_008F02C0),
                                                   0x7d0, 0x7fff, 0x1fff,
                                                   0xffff>);
NFS_BIND_CODE(0x004ac890, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_009148F8), NFS_COPY_LOCATION(data_008F02C8),
                                                   0x1f4, 0x7fff, 0x1fff,
                                                   0xffff>);
NFS_DIAGNOSTIC_CODE(0x004ac890, nfs::audio::ClampSettings4<NFS_COPY_LOCATION(bss_009148F8), NFS_COPY_LOCATION(data_008F02C8),
                                                   0x1f4, 0x7fff, 0x1fff,
                                                   0xffff>);
