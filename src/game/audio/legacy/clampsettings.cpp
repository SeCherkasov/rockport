#include "core/fill.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



namespace nfs::sweep24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct AudioArenaSlot {
    unsigned base;
    unsigned size;
};
constexpr int kAudioArenaSlotCount = 4;
using AudioArenaSlotArray = AudioArenaSlot[kAudioArenaSlotCount];
static_assert(sizeof(AudioArenaSlot) == 8);
static_assert(sizeof(AudioArenaSlotArray) == 0x20);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
AudioArenaSlotArray audioArenaSlots{};
#endif

volatile AudioArenaSlotArray& ArenaSlots() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<volatile AudioArenaSlotArray*>(0x00914A5Cu);
#else
    return audioArenaSlots;
#endif
}

// `mov eax,[ecx]; call [eax+off]` -- the slot at a byte offset into the
// object's table, spelled the way the disassembler spells it.
template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    unsigned char* table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x004AF0A0

// A look-up through the object at ds:0x00911F8C, and, when it answers,
// the same key handed to the answer's own slot +0x0C. The second call's answer
// is dropped; the first one's is given back.
void* NFS_STDCALL EAXSound_SpawnHelicopter(void* key) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return nullptr;
    }
    void* registry = NFS_OBJ(bss_00911F8C);
    void* found =
        VirtualAt<void* NFS_THISCALL(void*, void*)>(registry, 0xc)(registry,
                                                                   key);
    if (found == nullptr) {
        return nullptr;
    }
    VirtualAt<void NFS_THISCALL(void*, void*)>(found, 0xc)(found, key);
    return found;
}

// --------------------------------------------------------------- 0x004B4330

// A flag at +0x138 raised only when two gates at +0x228 and +0x84 of two
// different owners are both clear and the number slot +0x44 answers is not
// above the constant at 0x00896440. `test ah,0x41` after `fcomp` is C3 or C0,
// so the branch that raises the flag is "less or equal", not "greater".
bool NFS_THISCALL MeasureBelowLimit_4b4330(void* self) {
    bool raised = false;
    void* owner = At<void*>(At<void*>(self, 0x14), 0x34);
    if (At<int>(owner, 0x228) == 0 &&
        At<int>(At<void*>(self, 0x2c), 0x84) == 0) {
        const float measured =
            VirtualAt<float NFS_THISCALL(void*)>(self, 0x44)(self);
        raised = !(measured > NFS_OBJ(rdata_00896440));
    }
    At<unsigned char>(self, 0x138) = raised ? 1 : 0;
    return raised;
}

// --------------------------------------------------------------- 0x004DD540

// Three numbers answered for a code between one and twelve, through a jump
// table of twelve entries at 0x004DD65C. Codes six and ten share the default
// row, five and seven share one row and eight and nine share another; the
// third row is written by falling into the seventh's tail, which is why its
// two trailing numbers are the seventh's.
void DescribeCode_4dd540(int code, int* first, int* second, int* third) {
    switch (code) {
        case 1: *first = 0x39; *second = 3; *third = 6; return;
        case 2: *first = 0x09; *second = 3; *third = 6; return;
        case 3: *first = 0x21; *second = 2; *third = 6; return;
        case 4: *first = 0x4b; *second = 3; *third = 3; return;
        case 5: *first = 0x54; *second = 2; *third = 3; return;
        case 7: *first = 0x54; *second = 2; *third = 3; return;
        case 8: *first = 0x2d; *second = 2; *third = 6; return;
        case 9: *first = 0x2d; *second = 2; *third = 6; return;
        case 11: *first = 0x1b; *second = 2; *third = 3; return;
        case 12: *first = 0x15; *second = 1; *third = 6; return;
        default: *first = 0x00; *second = 3; *third = 3; return;
    }
}

// --------------------------------------------------------------- 0x004DECC0

// A bump allocation out of the arena between ds:0x0091432C and
// ds:0x00914330, recorded in the first free one of four slots of
// {base, size} at 0x00914A5C. It refuses when the arena has not been opened,
// when somebody has already spilled past it, when the total would pass
// 0xA000, and when all four slots are taken. The base is rounded up to
// sixteen and the arena's cursor left just past the block.
//
// The first argument is never read: the original takes its size from the
// second stack word and nothing from the first.
void* TakeArenaSlot_4decc0(int, unsigned size) {
    const unsigned base = Global<unsigned>(NFS_AT(bss_0091432C));
    if (base == 0 || Global<unsigned char>(NFS_AT(data_008EFCF0)) != 0) {
        return nullptr;
    }
    unsigned cursor = Global<unsigned>(NFS_AT(bss_00914330));
    if (static_cast<int>(cursor - base + size) > 0xa000) {
        return nullptr;
    }

    int free = -1;
    auto& slots = ArenaSlots();
    for (int slot = 0; slot < kAudioArenaSlotCount; ++slot) {
        if (free == -1 && slots[slot].base == 0) {
            free = slot;
        }
    }
    if (free == -1) {
        return nullptr;
    }

    cursor = (cursor + 0xf) & 0xfffffff0u;
    const unsigned answer = cursor;
    cursor += size;
    slots[free].size = size;
    Global<volatile unsigned>(NFS_AT(bss_00914330)) = cursor;
    slots[free].base = answer;
    return reinterpret_cast<void*>(answer);
}

// --------------------------------------------------------------- 0x004DED50

// The other half: the slot holding this base given back. It answers false and
// touches nothing when no slot holds it. When the last slot goes, the arena's
// cursor is wound back to its start and the spill flag at ds:0x008EFCF0
// cleared; while any other slot is still held, that flag is raised instead.
bool ReturnArenaSlot_4ded50(void* base) {
    int found = -1;
    bool others = false;

    auto& slots = ArenaSlots();
    for (int slot = 0; slot < kAudioArenaSlotCount; ++slot) {
        const unsigned held = slots[slot].base;
        if (held == reinterpret_cast<unsigned>(base)) {
            found = slot;
        } else if (held != 0) {
            others = true;
        }
    }
    if (found == -1) {
        return false;
    }

    if (others) {
        Global<volatile unsigned char>(NFS_AT(data_008EFCF0)) = 1;
    } else {
        const unsigned arenaBase = Global<unsigned>(NFS_AT(bss_0091432C));
        Global<volatile unsigned char>(NFS_AT(data_008EFCF0)) = 0;
        Global<volatile unsigned>(NFS_AT(bss_00914330)) = arenaBase;
    }
    slots[found].base = 0;
    slots[found].size = 0;
    return true;
}
namespace {

// The clamp the settings family below writes out by hand, once per setting:
// two branches, never a conditional move, and both comparisons signed. Where
// the lower bound is nought the original spells it `test eax,eax; jge` and
// where it is negative it spells it `cmp eax,LOW; jge`; the branch skipped is
// `xor eax,eax` in the first case and `mov eax,LOW` in the second, so the
// bound is inclusive on both ends either way. One copy (0x004BDE50) opens the
// low end with `jg` instead of `jge`, which is the same answer: the value it
// would let through is nought, and nought is the bound.
int Clamp(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
}

// Both ends of the settings family's tail are still the game's. The first is
// cdecl over (owner, block, object) and answers negative when it will not take
// the block; the second is a thiscall on the owner. Same two addresses, same
// two shapes, as src/game/audio/legacy/clamps.cpp already reads them.
using SubmitFn = int(unsigned owner, const int* block, void* self);
using PokeFn = void NFS_THISCALL(void* owner, unsigned token);

void* Submit(unsigned owner, unsigned token, const int* block, void* self) {
    if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(owner, block, self) < 0) {
        ::nfs::CodeAt<PokeFn>(0x0083198bu)(reinterpret_cast<void*>(owner), token);
        ::nfs::CodeAt<SubmitFn>(0x00831a8au)(owner, block, self);
    }
    return self;
}

}  // namespace

// ------------------------------------- the settings family, 23 more bodies

// The same form 23 times over: N signed settings arrive on the stack, each is
// held inside a range of its own and written into the block at +0x04, and the
// block is then offered to 0x00831A8A. A negative answer means it was not
// taken; the original pokes the owner through 0x0083198B and offers the very
// same block a second time, without looking at the second answer. The object
// is what comes back.
//
// Three copies of this form were already read in src/game/audio/legacy/clamps.cpp
// and the family runs much wider than that: 0x00831A8A has 40 callers, of
// which these 23 fall inside this range, are still the game's, and carry
// nothing but the form -- no exception frame, no call of their own, no
// instruction outside `mov`, `lea`, `push`, `pop`, `test`, `cmp`, `xor`,
// `add`, `jge`, `jle`, `jmp`, `call`, `ret`.
//
// Every one of them was read the same mechanical way and every reading was
// checked: exactly three calls and to those two addresses only; one
// `lea edi,[esi+0x4]`; the owner named by `mov ecx` and by `push` the same
// word; the fields consecutive from +0x04; the operand of `ret` equal to four
// times the number of settings. A copy that failed any of those is not here.
//
// The limits below are the two immediates of each setting's own pair of
// branches, taken as they stand. One setting has no branches at all --
// 0x004D3DD0 stores its second argument as it arrives -- and it is written
// that way.

// 0x004acb60 -- 6 settings, `ret 0x18`, owner 0x91484c, token 0x8f0300.
void* NFS_THISCALL ClampSettings_4acb60(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, -8192, 8192);
    block[2] = Clamp(a2, 0, 1);
    block[3] = Clamp(a3, 1, 2);
    block[4] = Clamp(a4, 0, 32767);
    block[5] = Clamp(a5, 0, 65535);
    return Submit(NFS_AT(bss_0091484C), NFS_AT(data_008F0300), block, self);
}

// 0x004acd40 -- 4 settings, `ret 0x10`, owner 0x91483c, token 0x8f0310.
void* NFS_THISCALL ClampSettings_4acd40(void* self, int a0, int a1, int a2,
    int a3) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, -8192, 8192);
    block[2] = Clamp(a2, 0, 32767);
    block[3] = Clamp(a3, 0, 65535);
    return Submit(NFS_AT(bss_0091483C), NFS_AT(data_008F0310), block, self);
}

// 0x004acf10 -- 5 settings, `ret 0x14`, owner 0x91489c, token 0x8f0330.
void* NFS_THISCALL ClampSettings_4acf10(void* self, int a0, int a1, int a2,
    int a3, int a4) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, -16383, 16383);
    block[3] = Clamp(a3, 0, 32767);
    block[4] = Clamp(a4, 0, 1);
    return Submit(NFS_AT(bss_0091489C), NFS_AT(data_008F0330), block, self);
}

// 0x004d2f60 -- 26 settings, `ret 0x68`, owner 0x914824, token 0x8f0248.
void* NFS_THISCALL ClampSettings_4d2f60(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11,
    int a12, int a13, int a14, int a15, int a16, int a17, int a18, int a19,
    int a20, int a21, int a22, int a23, int a24, int a25) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 99);
    block[1] = Clamp(a1, 0, 10000);
    block[2] = Clamp(a2, 0, 1024);
    block[3] = Clamp(a3, 0, 1024);
    block[4] = Clamp(a4, -32767, 0);
    block[5] = Clamp(a5, -32767, 0);
    block[6] = Clamp(a6, 0, 1024);
    block[7] = Clamp(a7, 0, 1024);
    block[8] = Clamp(a8, 0, 1024);
    block[9] = Clamp(a9, 0, 1024);
    block[10] = Clamp(a10, 0, 32767);
    block[11] = Clamp(a11, 0, 4096);
    block[12] = Clamp(a12, 0, 2);
    block[13] = Clamp(a13, -32767, 0);
    block[14] = Clamp(a14, 0, 32767);
    block[15] = Clamp(a15, 0, 65536);
    block[16] = Clamp(a16, -16383, 16383);
    block[17] = Clamp(a17, 0, 1024);
    block[18] = Clamp(a18, -10000, 10000);
    block[19] = Clamp(a19, -10000, 10000);
    block[20] = Clamp(a20, -10000, 10000);
    block[21] = Clamp(a21, 0, 25000);
    block[22] = Clamp(a22, 0, 25000);
    block[23] = Clamp(a23, 0, 1024);
    block[24] = Clamp(a24, 0, 1);
    block[25] = Clamp(a25, 0, 32767);
    return Submit(NFS_AT(bss_00914824), NFS_AT(data_008F0248), block, self);
}

// 0x004d3410 -- 7 settings, `ret 0x1c`, owner 0x9147ec, token 0x8f0250.
void* NFS_THISCALL Csis_CAR_SWTN_CAR_SWTN(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 10);
    block[1] = Clamp(a1, 0, 100);
    block[2] = Clamp(a2, 0, 10000);
    block[3] = Clamp(a3, 0, 32787);
    block[4] = Clamp(a4, 0, 65536);
    block[5] = Clamp(a5, -16383, 16383);
    block[6] = Clamp(a6, 0, 1024);
    return Submit(NFS_AT(bss_009147EC), NFS_AT(data_008F0250), block, self);
}

// 0x004d3720 -- 9 settings, `ret 0x24`, owner 0x91488c, token 0x8f0258.
void* NFS_THISCALL ClampSettings_4d3720(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 60);
    block[1] = Clamp(a1, 0, 10000);
    block[2] = Clamp(a2, 0, 32787);
    block[3] = Clamp(a3, 0, 65536);
    block[4] = Clamp(a4, -16383, 16383);
    block[5] = Clamp(a5, 0, 1024);
    block[6] = Clamp(a6, 0, 25000);
    block[7] = Clamp(a7, 0, 32767);
    block[8] = Clamp(a8, 0, 32767);
    return Submit(NFS_AT(bss_0091488C), NFS_AT(data_008F0258), block, self);
}

// 0x004d3a60 -- 9 settings, `ret 0x24`, owner 0x914814, token 0x8f0260.
void* NFS_THISCALL ClampSettings_4d3a60(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 60);
    block[1] = Clamp(a1, 0, 10000);
    block[2] = Clamp(a2, 0, 32787);
    block[3] = Clamp(a3, 0, 65536);
    block[4] = Clamp(a4, -16383, 16383);
    block[5] = Clamp(a5, 0, 25000);
    block[6] = Clamp(a6, 0, 32767);
    block[7] = Clamp(a7, 0, 32767);
    block[8] = Clamp(a8, 0, 1);
    return Submit(NFS_AT(bss_00914814), NFS_AT(data_008F0260), block, self);
}

// 0x004d3dd0 -- 11 settings, `ret 0x2c`, owner 0x91485c, token 0x8f0268.
void* NFS_THISCALL ClampSettings_4d3dd0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 100);
    block[1] = a1;
    block[2] = Clamp(a2, 0, 10000);
    block[3] = Clamp(a3, 0, 32787);
    block[4] = Clamp(a4, 0, 65536);
    block[5] = Clamp(a5, -16383, 16383);
    block[6] = Clamp(a6, 0, 1024);
    block[7] = Clamp(a7, 0, 1024);
    block[8] = Clamp(a8, 0, 1);
    block[9] = Clamp(a9, 0, 1);
    block[10] = Clamp(a10, 0, 1);
    return Submit(NFS_AT(bss_0091485C), NFS_AT(data_008F0268), block, self);
}

// 0x004d4180 -- 11 settings, `ret 0x2c`, owner 0x914a4c, token 0x8f0278.
void* NFS_THISCALL ClampSettings_4d4180(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 15);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 8191);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 2);
    block[5] = Clamp(a5, 0, 127);
    block[6] = Clamp(a6, 0, 1024);
    block[7] = Clamp(a7, 0, 25000);
    block[8] = Clamp(a8, 0, 25000);
    block[9] = Clamp(a9, 0, 32767);
    block[10] = Clamp(a10, 0, 32767);
    return Submit(NFS_AT(bss_00914A4C), NFS_AT(data_008F0278), block, self);
}

// 0x004d4540 -- 11 settings, `ret 0x2c`, owner 0x914944, token 0x8f0280.
void* NFS_THISCALL ClampSettings_4d4540(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 15);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 8191);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 2);
    block[5] = Clamp(a5, 0, 127);
    block[6] = Clamp(a6, 0, 1024);
    block[7] = Clamp(a7, 0, 25000);
    block[8] = Clamp(a8, 0, 25000);
    block[9] = Clamp(a9, 0, 32767);
    block[10] = Clamp(a10, 0, 32767);
    return Submit(NFS_AT(bss_00914944), NFS_AT(data_008F0280), block, self);
}

// 0x004d4cb0 -- 14 settings, `ret 0x38`, owner 0x9147fc, token 0x8f0298.
void* NFS_THISCALL ClampSettings_4d4cb0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11,
    int a12, int a13) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 16384);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 32767);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 65535);
    block[5] = Clamp(a5, 0, 1040);
    block[6] = Clamp(a6, 0, 1023);
    block[7] = Clamp(a7, 0, 1);
    block[8] = Clamp(a8, 0, 32767);
    block[9] = Clamp(a9, 0, 25000);
    block[10] = Clamp(a10, 0, 25000);
    block[11] = Clamp(a11, 0, 32767);
    block[12] = Clamp(a12, 0, 32767);
    block[13] = Clamp(a13, 0, 60);
    return Submit(NFS_AT(bss_009147FC), NFS_AT(data_008F0298), block, self);
}

// 0x004d4fa0 -- 4 settings, `ret 0x10`, owner 0x9147d4, token 0x8f02a0.
void* NFS_THISCALL ClampSettings_4d4fa0(void* self, int a0, int a1, int a2,
    int a3) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, -8191, 8191);
    block[2] = Clamp(a2, -12000, 20000);
    block[3] = Clamp(a3, 0, 1040);
    return Submit(NFS_AT(bss_009147D4), NFS_AT(data_008F02A0), block, self);
}

// 0x004d5270 -- 9 settings, `ret 0x24`, owner 0x9148d4, token 0x8f02a8.
void* NFS_THISCALL ClampSettings_4d5270(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 15);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, -16383, 16383);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 1023);
    block[5] = Clamp(a5, 0, 25000);
    block[6] = Clamp(a6, 0, 25000);
    block[7] = Clamp(a7, 0, 32767);
    block[8] = Clamp(a8, 0, 32767);
    return Submit(NFS_AT(bss_009148D4), NFS_AT(data_008F02A8), block, self);
}

// 0x004d5590 -- 8 settings, `ret 0x20`, owner 0x914844, token 0x8f02b0.
void* NFS_THISCALL ClampSettings_4d5590(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 15);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, -16383, 16383);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 25000);
    block[5] = Clamp(a5, 0, 25000);
    block[6] = Clamp(a6, 0, 32767);
    block[7] = Clamp(a7, 0, 32767);
    return Submit(NFS_AT(bss_00914844), NFS_AT(data_008F02B0), block, self);
}

// 0x004d6480 -- 9 settings, `ret 0x24`, owner 0x914934, token 0x8f0230.
void* NFS_THISCALL ClampSettings_4d6480(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, -16384, 16384);
    block[2] = Clamp(a2, 0, 65535);
    block[3] = Clamp(a3, 0, 1024);
    block[4] = Clamp(a4, 0, 7);
    block[5] = Clamp(a5, 0, 25000);
    block[6] = Clamp(a6, 0, 25000);
    block[7] = Clamp(a7, 0, 32767);
    block[8] = Clamp(a8, 0, 32767);
    return Submit(NFS_AT(bss_00914934), NFS_AT(data_008F0230), block, self);
}

// 0x004d6ad0 -- 8 settings, `ret 0x20`, owner 0x914894, token 0x8f02e0.
void* NFS_THISCALL ClampSettings_4d6ad0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, 0, 65535);
    block[2] = Clamp(a2, 0, 1);
    block[3] = Clamp(a3, 0, 16383);
    block[4] = Clamp(a4, 0, 25000);
    block[5] = Clamp(a5, 0, 25000);
    block[6] = Clamp(a6, 0, 32767);
    block[7] = Clamp(a7, 0, 32767);
    return Submit(NFS_AT(bss_00914894), NFS_AT(data_008F02E0), block, self);
}

// 0x004d6d50 -- 6 settings, `ret 0x18`, owner 0x914874, token 0x8f02e8.
void* NFS_THISCALL ClampSettings_4d6d50(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 2);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 8191);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 2);
    block[5] = Clamp(a5, 0, 1);
    return Submit(NFS_AT(bss_00914874), NFS_AT(data_008F02E8), block, self);
}

// 0x004d72e0 -- 22 settings, `ret 0x58`, owner 0x9147dc, token 0x8f02f8.
void* NFS_THISCALL ClampSettings_4d72e0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11,
    int a12, int a13, int a14, int a15, int a16, int a17, int a18, int a19,
    int a20, int a21) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 32767);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 3);
    block[5] = Clamp(a5, -16384, 16384);
    block[6] = Clamp(a6, 0, 1023);
    block[7] = Clamp(a7, 0, 1000);
    block[8] = Clamp(a8, 0, 1024);
    block[9] = Clamp(a9, 0, 1023);
    block[10] = Clamp(a10, 0, 1023);
    block[11] = Clamp(a11, 0, 5);
    block[12] = Clamp(a12, -1023, 1023);
    block[13] = Clamp(a13, -1023, 1023);
    block[14] = Clamp(a14, 0, 1023);
    block[15] = Clamp(a15, -1023, 1023);
    block[16] = Clamp(a16, -1023, 1023);
    block[17] = Clamp(a17, 0, 1023);
    block[18] = Clamp(a18, 0, 25000);
    block[19] = Clamp(a19, 0, 25000);
    block[20] = Clamp(a20, 0, 32767);
    block[21] = Clamp(a21, 0, 32767);
    return Submit(NFS_AT(bss_009147DC), NFS_AT(data_008F02F8), block, self);
}

// 0x004d7810 -- 12 settings, `ret 0x30`, owner 0x9148cc, token 0x8f0308.
void* NFS_THISCALL ClampSettings_4d7810(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, -8192, 8192);
    block[2] = Clamp(a2, 0, 1);
    block[3] = Clamp(a3, 0, 32767);
    block[4] = Clamp(a4, 0, 65535);
    block[5] = Clamp(a5, 0, 1024);
    block[6] = Clamp(a6, -100, 100);
    block[7] = Clamp(a7, 0, 25000);
    block[8] = Clamp(a8, 0, 25000);
    block[9] = Clamp(a9, 0, 32767);
    block[10] = Clamp(a10, 0, 32767);
    block[11] = Clamp(a11, 0, 1023);
    return Submit(NFS_AT(bss_009148CC), NFS_AT(data_008F0308), block, self);
}

// 0x004d7bd0 -- 10 settings, `ret 0x28`, owner 0x9147e4, token 0x8f0318.
void* NFS_THISCALL ClampSettings_4d7bd0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7, int a8, int a9) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 3);
    block[1] = Clamp(a1, -32767, 0);
    block[2] = Clamp(a2, 0, 32767);
    block[3] = Clamp(a3, -12000, 19000);
    block[4] = Clamp(a4, -16383, 16383);
    block[5] = Clamp(a5, 0, 1);
    block[6] = Clamp(a6, 0, 25000);
    block[7] = Clamp(a7, 0, 25000);
    block[8] = Clamp(a8, 0, 32767);
    block[9] = Clamp(a9, 0, 32767);
    return Submit(NFS_AT(bss_009147E4), NFS_AT(data_008F0318), block, self);
}

// 0x004d7f00 -- 8 settings, `ret 0x20`, owner 0x914a7c, token 0x8f0320.
void* NFS_THISCALL ClampSettings_4d7f00(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5, int a6, int a7) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, -11999, 16384);
    block[3] = Clamp(a3, -16383, 16383);
    block[4] = Clamp(a4, 0, 1);
    block[5] = Clamp(a5, 0, 32767);
    block[6] = Clamp(a6, 0, 1);
    block[7] = Clamp(a7, 0, 32767);
    return Submit(NFS_AT(bss_00914A7C), NFS_AT(data_008F0320), block, self);
}

// 0x004d81a0 -- 6 settings, `ret 0x18`, owner 0x91481c, token 0x8f0328.
void* NFS_THISCALL ClampSettings_4d81a0(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 32767);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, -11999, 16384);
    block[3] = Clamp(a3, -16383, 16383);
    block[4] = Clamp(a4, 0, 32767);
    block[5] = Clamp(a5, 0, 1);
    return Submit(NFS_AT(bss_0091481C), NFS_AT(data_008F0328), block, self);
}

// 0x004d8720 -- 6 settings, `ret 0x18`, owner 0x914804, token 0x8f0358.
void* NFS_THISCALL Csis_FX_TURBO_01_FX_TURBO_01(void* self, int a0, int a1, int a2,
    int a3, int a4, int a5) {
    int* const block =
        reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x4);
    block[0] = Clamp(a0, 0, 5);
    block[1] = Clamp(a1, 0, 32767);
    block[2] = Clamp(a2, 0, 1024);
    block[3] = Clamp(a3, 0, 65535);
    block[4] = Clamp(a4, 0, 1024);
    block[5] = Clamp(a5, 0, 10000);
    return Submit(NFS_AT(bss_00914804), NFS_AT(data_008F0358), block, self);
}

}  // namespace nfs::sweep24

NFS_BIND_CODE(0x004af0a0, nfs::sweep24::EAXSound_SpawnHelicopter);
NFS_DIAGNOSTIC_CODE(0x004af0a0, nfs::sweep24::EAXSound_SpawnHelicopter);
NFS_BIND_CODE(0x004b4330, nfs::sweep24::MeasureBelowLimit_4b4330);
NFS_DIAGNOSTIC_CODE(0x004b4330, nfs::sweep24::MeasureBelowLimit_4b4330);
NFS_BIND_CODE(0x004dd540, nfs::sweep24::DescribeCode_4dd540);
NFS_DIAGNOSTIC_CODE(0x004dd540, nfs::sweep24::DescribeCode_4dd540);
NFS_BIND_CODE(0x004decc0, nfs::sweep24::TakeArenaSlot_4decc0);
NFS_DIAGNOSTIC_CODE(0x004decc0, nfs::sweep24::TakeArenaSlot_4decc0);
NFS_BIND_CODE(0x004ded50, nfs::sweep24::ReturnArenaSlot_4ded50);
NFS_DIAGNOSTIC_CODE(0x004ded50, nfs::sweep24::ReturnArenaSlot_4ded50);
NFS_BIND_CODE(0x004acb60, nfs::sweep24::ClampSettings_4acb60);
NFS_DIAGNOSTIC_CODE(0x004acb60, nfs::sweep24::ClampSettings_4acb60);
NFS_BIND_CODE(0x004acd40, nfs::sweep24::ClampSettings_4acd40);
NFS_DIAGNOSTIC_CODE(0x004acd40, nfs::sweep24::ClampSettings_4acd40);
NFS_BIND_CODE(0x004acf10, nfs::sweep24::ClampSettings_4acf10);
NFS_DIAGNOSTIC_CODE(0x004acf10, nfs::sweep24::ClampSettings_4acf10);
NFS_BIND_CODE(0x004d2f60, nfs::sweep24::ClampSettings_4d2f60);
NFS_DIAGNOSTIC_CODE(0x004d2f60, nfs::sweep24::ClampSettings_4d2f60);
NFS_BIND_CODE(0x004d3410, nfs::sweep24::Csis_CAR_SWTN_CAR_SWTN);
NFS_DIAGNOSTIC_CODE(0x004d3410, nfs::sweep24::Csis_CAR_SWTN_CAR_SWTN);
NFS_BIND_CODE(0x004d3720, nfs::sweep24::ClampSettings_4d3720);
NFS_DIAGNOSTIC_CODE(0x004d3720, nfs::sweep24::ClampSettings_4d3720);
NFS_BIND_CODE(0x004d3a60, nfs::sweep24::ClampSettings_4d3a60);
NFS_DIAGNOSTIC_CODE(0x004d3a60, nfs::sweep24::ClampSettings_4d3a60);
NFS_BIND_CODE(0x004d3dd0, nfs::sweep24::ClampSettings_4d3dd0);
NFS_DIAGNOSTIC_CODE(0x004d3dd0, nfs::sweep24::ClampSettings_4d3dd0);
NFS_BIND_CODE(0x004d4180, nfs::sweep24::ClampSettings_4d4180);
NFS_DIAGNOSTIC_CODE(0x004d4180, nfs::sweep24::ClampSettings_4d4180);
NFS_BIND_CODE(0x004d4540, nfs::sweep24::ClampSettings_4d4540);
NFS_DIAGNOSTIC_CODE(0x004d4540, nfs::sweep24::ClampSettings_4d4540);
NFS_BIND_CODE(0x004d4cb0, nfs::sweep24::ClampSettings_4d4cb0);
NFS_DIAGNOSTIC_CODE(0x004d4cb0, nfs::sweep24::ClampSettings_4d4cb0);
NFS_BIND_CODE(0x004d4fa0, nfs::sweep24::ClampSettings_4d4fa0);
NFS_DIAGNOSTIC_CODE(0x004d4fa0, nfs::sweep24::ClampSettings_4d4fa0);
NFS_BIND_CODE(0x004d5270, nfs::sweep24::ClampSettings_4d5270);
NFS_DIAGNOSTIC_CODE(0x004d5270, nfs::sweep24::ClampSettings_4d5270);
NFS_BIND_CODE(0x004d5590, nfs::sweep24::ClampSettings_4d5590);
NFS_DIAGNOSTIC_CODE(0x004d5590, nfs::sweep24::ClampSettings_4d5590);
NFS_BIND_CODE(0x004d6480, nfs::sweep24::ClampSettings_4d6480);
NFS_DIAGNOSTIC_CODE(0x004d6480, nfs::sweep24::ClampSettings_4d6480);
NFS_BIND_CODE(0x004d6ad0, nfs::sweep24::ClampSettings_4d6ad0);
NFS_DIAGNOSTIC_CODE(0x004d6ad0, nfs::sweep24::ClampSettings_4d6ad0);
NFS_BIND_CODE(0x004d6d50, nfs::sweep24::ClampSettings_4d6d50);
NFS_DIAGNOSTIC_CODE(0x004d6d50, nfs::sweep24::ClampSettings_4d6d50);
NFS_BIND_CODE(0x004d72e0, nfs::sweep24::ClampSettings_4d72e0);
NFS_DIAGNOSTIC_CODE(0x004d72e0, nfs::sweep24::ClampSettings_4d72e0);
NFS_BIND_CODE(0x004d7810, nfs::sweep24::ClampSettings_4d7810);
NFS_DIAGNOSTIC_CODE(0x004d7810, nfs::sweep24::ClampSettings_4d7810);
NFS_BIND_CODE(0x004d7bd0, nfs::sweep24::ClampSettings_4d7bd0);
NFS_DIAGNOSTIC_CODE(0x004d7bd0, nfs::sweep24::ClampSettings_4d7bd0);
NFS_BIND_CODE(0x004d7f00, nfs::sweep24::ClampSettings_4d7f00);
NFS_DIAGNOSTIC_CODE(0x004d7f00, nfs::sweep24::ClampSettings_4d7f00);
NFS_BIND_CODE(0x004d81a0, nfs::sweep24::ClampSettings_4d81a0);
NFS_DIAGNOSTIC_CODE(0x004d81a0, nfs::sweep24::ClampSettings_4d81a0);
NFS_BIND_CODE(0x004d8720, nfs::sweep24::Csis_FX_TURBO_01_FX_TURBO_01);
NFS_DIAGNOSTIC_CODE(0x004d8720, nfs::sweep24::Csis_FX_TURBO_01_FX_TURBO_01);
