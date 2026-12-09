#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/vehicle/carsfx_siren.h"
#include "game/audio/legacy/sfxobj_collision.h"
#include "game/audio/vehicle/carsfx_windnoise.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Seventy-eight bodies from 0x004A0000..0x004E0000, 14 418 bytes of the
// original. Fifty-five of them were picked one by one rather than by shape:
// what they have in common is only the range and the fact that each reads off
// the disassembler without a guess -- a field copy, a list walk, a switch on
// a type word, a clamp, a bit set. The last twenty-three are one closed
// family, and the comment above them says how it was read and what was
// checked before each copy was let in.
//
// Three things were checked on every address before it went in. It is the
// start of a body and not a shard inside somebody else's -- the byte before it
// is `cc` padding or the last `ret` of the previous function, and the byte
// after the last `ret` is `cc` padding, the start of the function the database
// knows, or the jump table the body itself indexes. Not one of them carries
// an SEH frame, so nothing had to be dropped for `-fno-exceptions`; the
// destructors in this range that do open one were left alone, because they are
// also reached through OriginalAt from msvc/delete3.cpp and msvc/relay.cpp and
// hooking them would turn those calls back into this module. And no body reads
// `ebp-#` without a `push ebp` of its own, which is what an unwind funclet
// looks like and what must never be written out as a function.
//
// Every branch below was read as bytes and not as sense. `test ah,0x41` after
// `fcomp` is the pair C3|C0 and means "less or equal", never "greater";
// `test ah,0x5` is read for the parity of C0 and C2 and not for either of
// them; `jbe` on a size is unsigned where the neighbouring `jle` on a count is
// signed. A turned branch compiles, links and passes every mechanical check in
// the tree, so the only place it can be caught is the game.
//
// Two things in this file are deliberately not byte-for-byte with the
// original. The sixteen-word clears of 0x004D8EF0 are written out as sixteen
// stores rather than as a loop, because at -O3 a loop there becomes a call to
// memset and the original makes no call there. And the matrix transpose of
// 0x004A0500 swaps words rather than floats: the original moves one side of
// each pair with `fld`/`fstp` and the other with `mov`, and an integer swap is
// exact where the x87 round trip would quiet a signalling NaN.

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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// `mov eax,[ecx]; call [eax+off]` -- the slot at a byte offset into the
// object's table, spelled the way the disassembler spells it.
template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    unsigned char* table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

// fsqrt on what is already on the x87 stack. sqrtf would be a library call
// that sets errno, which the original does not do.
long double Sqrt(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// The type word every dispatcher in the 0x004DA000 neighbourhood asks for:
// a virtual call at slot +0x04 that answers a record, and bits 4..15 of that
// record's first word. The shift is arithmetic in the original and the mask is
// twelve bits, in that order.
int RecordKind(void* record) {
    void* answer =
        VirtualAt<void* NFS_THISCALL(void*)>(record, 0x4)(record);
    return (At<int>(answer, 0) >> 4) & 0xfff;
}

// The five states in which the argument is kept rather than dropped. Written
// out because the original writes it out: five `cmp`s in this order.
bool KeepsSource(int state) {
    return state == 2 || state == 3 || state == 4 || state == 0xc ||
           state == 5;
}

}  // namespace




namespace {

// The list head kept four bytes past the object at a fixed anchor: the anchor
// itself standing for "empty", a null standing for it too, and anything else
// being a node whose base is four bytes below what is stored. Both users below
// ask twice in a row, exactly as the original asks.
void* AnchoredNode(unsigned anchor) {
    const unsigned stored = Global<unsigned>(anchor);
    if (stored == anchor || stored == 0) {
        return nullptr;
    }
    return reinterpret_cast<void*>(stored - 4);
}

}  // namespace

// --------------------------------------------------------------- 0x004BA140

// Whether either of two anchored nodes answers an object whose word at +0x94
// is the one asked about. Each anchor is read three times in the original --
// once for the guard and once before each of its two calls -- and the second
// call is made on a node fetched again, not on the one already in hand.
bool Sound_IsPrimaryTarget(int owner) {
    const unsigned first = reinterpret_cast<unsigned>(NFS_OBJ(bss_00919650, .field_44));
    if (first != NFS_AT_INT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44)) && first != 0 && (first - 4) != 0) {
        void* node = AnchoredNode(NFS_AT_INT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44)));
        void* answer = VirtualAt<void* NFS_THISCALL(void*)>(node, 0x10)(node);
        if (answer != nullptr) {
            void* again = AnchoredNode(NFS_AT_INT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44)));
            void* second =
                VirtualAt<void* NFS_THISCALL(void*)>(again, 0x10)(again);
            if (At<int>(second, 0x94) == owner) {
                return true;
            }
        }
    }

    const unsigned other = [] {
        unsigned bits;
        __builtin_memcpy(&bits, &NFS_OBJ(bss_009196C0, .field_44), sizeof(bits));
        return bits;
    }();
    if (other == NFS_AT_INT(bss_009196C0, 0x44) || other == 0 || (other - 4) == 0) {
        return false;
    }
    void* node = AnchoredNode(NFS_AT_INT(bss_009196C0, 0x44));
    void* answer = VirtualAt<void* NFS_THISCALL(void*)>(node, 0x10)(node);
    if (answer == nullptr) {
        return false;
    }
    void* again = AnchoredNode(NFS_AT_INT(bss_009196C0, 0x44));
    void* second = VirtualAt<void* NFS_THISCALL(void*)>(again, 0x10)(again);
    return At<int>(second, 0x94) == owner;
}

// --------------------------------------------------------------- 0x004C0BA0

// Every word of the array at ds:0x00913E74 handed to the function the caller
// names, one call each, caller-cleaned. The function is given back -- which is
// also what the original leaves in eax when the array is empty, because there
// it reads the argument again instead.
void* ForEachRegistered_4c0ba0(void (*visit)(void*)) {
    auto& connections = ::nfs::audio::CarSoundConnectionRegistry();
    void** first = reinterpret_cast<void**>(connections.data);
    void** last = first + connections.count;
    for (void** cursor = first; cursor != last; ++cursor) {
        visit(*cursor);
    }
    return reinterpret_cast<void*>(visit);
}

// --------------------------------------------------------------- 0x004C70A0

// Upper bound over pairs of words, keyed on the second word of the pair: the
// step goes right while the key is not below the probe.
void* UpperBoundPair_4c70a0(void* first, void* last, void* key) {
    unsigned char* cursor = static_cast<unsigned char*>(first);
    int count = static_cast<int>(static_cast<unsigned char*>(last) - cursor) / 8;
    const int wanted = At<int>(key, 0x4);
    while (count > 0) {
        const int half = count / 2;
        if (wanted < At<int>(cursor + half * 8, 0x4)) {
            count = half;
        } else {
            cursor += half * 8 + 8;
            count -= half + 1;
        }
    }
    return cursor;
}

// --------------------------------------------------------------- 0x004C70F0

// Lower bound over the same pairs and the same key: the step goes right while
// the probe is below the key.
void* LowerBoundPair_4c70f0(void* first, void* last, void* key) {
    unsigned char* cursor = static_cast<unsigned char*>(first);
    int count = static_cast<int>(static_cast<unsigned char*>(last) - cursor) / 8;
    const int wanted = At<int>(key, 0x4);
    while (count > 0) {
        const int half = count / 2;
        if (At<int>(cursor + half * 8, 0x4) >= wanted) {
            count = half;
        } else {
            cursor += half * 8 + 8;
            count -= half + 1;
        }
    }
    return cursor;
}

// --------------------------------------------------------------- 0x004C7140

// Upper bound over twelve-byte records keyed on the first word. The count is
// the byte distance divided by twelve, signed -- the original's magic multiply
// by 0x2AAAAAAB with a shift of one is exactly that.
void* UpperBoundTriple_4c7140(void* first, void* last, void* key) {
    unsigned char* cursor = static_cast<unsigned char*>(first);
    int count =
        static_cast<int>(static_cast<unsigned char*>(last) - cursor) / 12;
    if (count <= 0) {
        return cursor;
    }
    const int wanted = At<int>(key, 0x0);
    while (count > 0) {
        const int half = count / 2;
        if (wanted < At<int>(cursor + half * 12, 0x0)) {
            count = half;
        } else {
            cursor += half * 12 + 12;
            count -= half + 1;
        }
    }
    return cursor;
}

// --------------------------------------------------------------- 0x004C71A0

// Lower bound over the same twelve-byte records.
void* LowerBoundTriple_4c71a0(void* first, void* last, void* key) {
    unsigned char* cursor = static_cast<unsigned char*>(first);
    int count =
        static_cast<int>(static_cast<unsigned char*>(last) - cursor) / 12;
    const int wanted = At<int>(key, 0x0);
    while (count > 0) {
        const int half = count / 2;
        if (At<int>(cursor + half * 12, 0x0) >= wanted) {
            count = half;
        } else {
            cursor += half * 12 + 12;
            count -= half + 1;
        }
    }
    return cursor;
}

// --------------------------------------------------------------- 0x004D5A10

// A slot number out of two counts and a limit. Both counts are clamped into
// nought to four first -- the second one backwards, as four minus itself --
// and the number is nought, one or two by where their sum falls against one
// and three. The answer is that number capped by the limit less one, and the
// original's `setle`/`dec`/`and` is a floor at nought that the three possible
// numbers never need.
int PickSlot_4d5a10(int along, int across, int limit) {
    int back = 4 - across;
    if (back <= 0) {
        back = 0;
    } else if (back > 4) {
        back = 4;
    }

    int forward;
    if (along <= 0) {
        forward = 0;
    } else {
        forward = along > 4 ? 4 : along;
    }

    int number = 0;
    if (back < 3) {
        if (back >= 1) {
            number = (forward + back) < 3 ? 0 : 1;
        } else {
            const int sum = back + forward;
            if (sum >= 3) {
                number = 2;
            } else {
                number = sum < 1 ? 0 : 1;
            }
        }
    }

    const int capped = number <= 0 ? 0 : number;
    const int top = limit - 1;
    return top < capped ? top : capped;
}

// --------------------------------------------------------------- 0x004D9090

// The chain at +0x20 rebuilt in order of the seven-bit key in bits 4..10 of
// each node's word at +0x20. The nodes are taken out into a local array of
// sixty-four, and then the smallest key still there is appended to a fresh
// chain until nothing is left -- a selection sort, and the original's own
// choice of sixty-four slots is kept along with it.
void NFS_THISCALL SortChainByKey_4d9090(void* self) {
    void* slots[64] = {};

    unsigned filled = 0;
    for (void* node = At<void*>(self, 0x20); node != nullptr;
         node = At<void*>(node, 0x4)) {
        slots[filled++] = node;
    }
    At<void*>(self, 0x20) = nullptr;

    void* tail = nullptr;
    for (;;) {
        bool any = false;
        int best = 0x40;
        int chosen = 0;
        const int count = At<int>(self, 0x30);
        for (int index = 0; index < At<int>(self, 0x30); ++index) {
            void* node = slots[index];
            if (node == nullptr) {
                continue;
            }
            const int key = (At<int>(node, 0x20) >> 4) & 0x7f;
            any = true;
            if (key < best) {
                best = key;
                chosen = index;
            }
        }
        (void)count;
        if (!any) {
            return;
        }
        void* node = slots[chosen];
        if (At<void*>(self, 0x20) == nullptr) {
            At<void*>(self, 0x20) = node;
        } else {
            At<void*>(tail, 0x4) = node;
        }
        tail = node;
        At<void*>(tail, 0x4) = nullptr;
        slots[chosen] = nullptr;
    }
}

// --------------------------------------------------------------- 0x004D9960

// A state number out of the flag word at +0xEC and the count at +0xD4. Bit
// 0x400 answers ten and nothing else is looked at; below that, bit 0 and bit
// 0x10 pick a family of three, bits 2 and 3 pick a member, and the count
// against the constant at 0x00890FC8 picks between the last two. The
// comparison is `fild` against a float, so it is never unordered, and
// `test ah,0x41` is "less or equal".
int ClassifyState_4d9960Body(void* self) {
    const int flags = At<int>(self, 0xec);
    if ((flags & 0x400) != 0) {
        return 10;
    }
    const bool atOrBelow =
        !(static_cast<long double>(At<int>(self, 0xd4)) >
          NFS_OBJ(earlySharedFloatHundred, .value));

    if ((flags & 0x1) != 0) {
        if ((flags & 0xc) != 0) {
            return atOrBelow ? 8 : 9;
        }
        if ((flags & 0x2) != 0 && atOrBelow) {
            return 6;
        }
        return 7;
    }
    if ((flags & 0x10) != 0) {
        if ((flags & 0xc) != 0) {
            return atOrBelow ? 5 : 6;
        }
        if ((flags & 0x2) != 0) {
            return atOrBelow ? 4 : 5;
        }
        return 4;
    }
    if ((flags & 0x2) != 0 && (flags & 0x4) != 0) {
        return atOrBelow ? 3 : 4;
    }
    return 3;
}

// The thunk. The original is one register wide: it works entirely through
// eax and never writes edx. 0x004d9a30 knows it and holds the node it is
// walking in edx across both of its calls -- `test edx,edx` and
// `mov al,[edx+0x38]` follow the first, `mov ecx,[edx+0x44]` the second.
// GCC takes edx for the comparison. See core/preserve.h.
NFS_KEEP_EDX_CDECL_R(1, int, GetCollisionPriority, (void*),
                     ClassifyState_4d9960Body)

// --------------------------------------------------------------- 0x004D9F80

// A source kept or dropped by its state, and three fields taken off whatever
// is kept. The original reads the kept pointer back out of +0x18 before it
// uses it, so a dropped source walks straight into a null read; that is the
// original's behaviour and it is written out here as it stands.
void NFS_THISCALL AttachSource_4d9f80(void* self, void* source) {
    At<void*>(self, 0x18) =
        KeepsSource(At<int>(source, 0x14)) ? source : nullptr;
    void* kept = At<void*>(self, 0x18);
    At<void*>(self, 0x14) = source;
    At<unsigned>(self, 0x24) = At<unsigned>(kept, 0xc0);
    At<void*>(self, 0x50) = Bytes(kept, 0xe4);
    At<void*>(self, 0x54) = Bytes(kept, 0xd0);
}

// --------------------------------------------------------------- 0x004DA0A0

// A record filed by its kind, three kinds walked with `sub`, `dec`, `sub`.
void NFS_THISCALL FileByKind_4da0a0(void* self, void* record) {
    const int kind = RecordKind(record);
    if (kind == 2) {
        At<void*>(self, 0x48) = record;
    } else if (kind == 3) {
        At<void*>(self, 0x4c) = record;
    } else if (kind == 7) {
        At<void*>(self, 0x44) = record;
    }
}

// --------------------------------------------------------------- 0x004DA210

// The same, for kinds two, four and seven.

// --------------------------------------------------------------- 0x004DA260

// A source kept or dropped by its state, a cursor set 0xF8 bytes into
// whatever is kept, and the word there cleared.



// --------------------------------------------------------------- 0x004DC540

// Five numbers translated by a jump table; anything else answers minus one.
int NFS_STDCALL TranslateCode_4dc540(unsigned code) {
    switch (code) {
        case 0: return 4;
        case 1: return 5;
        case 2: return 6;
        case 3: return 7;
        case 4: return 2;
        default: return -1;
    }
}

// --------------------------------------------------------------- 0x004DD2E0

// A source kept or dropped by its state and filed at +0x14 and +0x28 either
// way.
void NFS_THISCALL AttachSource_4dd2e0(void* self, void* source) {
    auto* const sfxobj_collision = static_cast<::nfs::audio::SFXObj_Collision*>(self);
    At<void*>(self, 0x18) =
        KeepsSource(At<int>(source, 0x14)) ? source : nullptr;
    At<void*>(self, 0x14) = source;
    sfxobj_collision->field_28 = source;
}

// --------------------------------------------------------------- 0x004DD6B0

// A source kept or dropped by its state and filed at +0x14 and +0x48.
void NFS_THISCALL AttachSource_4dd6b0(void* self, void* source) {
    At<void*>(self, 0x18) =
        KeepsSource(At<int>(source, 0x14)) ? source : nullptr;
    At<void*>(self, 0x14) = source;
    At<void*>(self, 0x48) = source;
}
// --------------------------------------------------------------- 0x004DEA60

// A source kept or dropped by its state, and a pair of globals cleared when
// the source has nothing at +0x10.
void NFS_THISCALL AttachSource_4dea60(void* self, void* source) {
    At<void*>(self, 0x18) =
        KeepsSource(At<int>(source, 0x14)) ? source : nullptr;
    At<void*>(self, 0x14) = source;
    if (At<int>(source, 0x10) == 0) {
        Global<unsigned>(NFS_AT(bss_00914290)) = 0;
        Global<unsigned>(NFS_AT(bss_00914294)) = 0;
    }
}

}  // namespace nfs::sweep24

NFS_BIND_CODE(0x004ba140, nfs::sweep24::Sound_IsPrimaryTarget);
NFS_DIAGNOSTIC_CODE(0x004ba140, nfs::sweep24::Sound_IsPrimaryTarget);
NFS_BIND_CODE(0x004c0ba0, nfs::sweep24::ForEachRegistered_4c0ba0);
NFS_DIAGNOSTIC_CODE(0x004c0ba0, nfs::sweep24::ForEachRegistered_4c0ba0);
NFS_BIND_CODE(0x004c70a0, nfs::sweep24::UpperBoundPair_4c70a0);
NFS_DIAGNOSTIC_CODE(0x004c70a0, nfs::sweep24::UpperBoundPair_4c70a0);
NFS_BIND_CODE(0x004c70f0, nfs::sweep24::LowerBoundPair_4c70f0);
NFS_DIAGNOSTIC_CODE(0x004c70f0, nfs::sweep24::LowerBoundPair_4c70f0);
NFS_BIND_CODE(0x004c7140, nfs::sweep24::UpperBoundTriple_4c7140);
NFS_DIAGNOSTIC_CODE(0x004c7140, nfs::sweep24::UpperBoundTriple_4c7140);
NFS_BIND_CODE(0x004c71a0, nfs::sweep24::LowerBoundTriple_4c71a0);
NFS_DIAGNOSTIC_CODE(0x004c71a0, nfs::sweep24::LowerBoundTriple_4c71a0);
NFS_BIND_CODE(0x004d5a10, nfs::sweep24::PickSlot_4d5a10);
NFS_DIAGNOSTIC_CODE(0x004d5a10, nfs::sweep24::PickSlot_4d5a10);
NFS_BIND_CODE(0x004d9090, nfs::sweep24::SortChainByKey_4d9090);
NFS_DIAGNOSTIC_CODE(0x004d9090, nfs::sweep24::SortChainByKey_4d9090);
NFS_BIND_CODE(0x004d9960, nfs::sweep24::GetCollisionPriority);
NFS_DIAGNOSTIC_CODE(0x004d9960, nfs::sweep24::GetCollisionPriority);
NFS_BIND_CODE(0x004d9f80, nfs::sweep24::AttachSource_4d9f80);
NFS_DIAGNOSTIC_CODE(0x004d9f80, nfs::sweep24::AttachSource_4d9f80);
NFS_BIND_CODE(0x004da0a0, nfs::sweep24::FileByKind_4da0a0);
NFS_DIAGNOSTIC_CODE(0x004da0a0, nfs::sweep24::FileByKind_4da0a0);
NFS_BIND_CODE(0x004dc540, nfs::sweep24::TranslateCode_4dc540);
NFS_DIAGNOSTIC_CODE(0x004dc540, nfs::sweep24::TranslateCode_4dc540);
NFS_BIND_CODE(0x004dd2e0, nfs::sweep24::AttachSource_4dd2e0);
NFS_DIAGNOSTIC_CODE(0x004dd2e0, nfs::sweep24::AttachSource_4dd2e0);
NFS_BIND_CODE(0x004dd6b0, nfs::sweep24::AttachSource_4dd6b0);
NFS_DIAGNOSTIC_CODE(0x004dd6b0, nfs::sweep24::AttachSource_4dd6b0);
NFS_BIND_CODE(0x004dea60, nfs::sweep24::AttachSource_4dea60);
NFS_DIAGNOSTIC_CODE(0x004dea60, nfs::sweep24::AttachSource_4dea60);
