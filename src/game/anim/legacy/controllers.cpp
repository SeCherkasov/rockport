#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/anim/controllers/camera_moment_records.h"
#include "game/anim/world_scene/entity_tree.h"
#include <bit>
#include "core/field.h"
#include "game/anim/legacy/canimworldscene.h"
#include "game/anim/legacy/worldaniminstancedirectory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/sequences/cworldanimctrl.h"
#include "game/world/streaming/streamed_record_ring.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
}  // namespace nfs::anim

// The animation-controller band at 0x00447F50..0x0044BF98, taken as one file.
//
// What holds it together is one object graph rather than one algorithm. A
// controller keeps three intrusive circular lists -- the one at +0x04 whose
// sentinel is the object itself, the one at +0x10 and the one at +0x2C -- and
// every list here is spelled the same way by MSVC: the stored pointer is the
// address of a member four bytes into the node, so each step reads the word
// and steps back four, and the walk ends on the address of the head word
// itself minus four. That shape is why so many bodies below look alike and why
// none of them can be folded together: the offsets, the field they test and
// the answer they give all differ.
//
// The rest is the registry these controllers live in: the global list at
// 0x0090DB24 whose entries carry a name table, the two chunk pointers at
// 0x0090D9D0 and 0x0090D9E4 that a loaded block binds and unbinds, and the
// nearest-node search at 0x004491E0 that scores candidates by distance plus a
// wrapped sixteen-bit heading difference.

namespace nfs::math {
long double Distance3(const float* a, const float* b);
}  // namespace nfs::math

namespace nfs::anim {
int NFS_THISCALL FindName_48e420(void* self, const char* name);
}  // namespace nfs::anim

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl

namespace nfs::str {
int Format(char* destination, const char* format, ...);
unsigned Hash(const char* text);
}  // namespace nfs::str

namespace nfs::world {
unsigned CountNodes_727170(const void* key, const void* tag);
}  // namespace nfs::world


namespace nfs::anim {
void* NFS_THISCALL FindByField_44a670(void* self, const void* wanted);
void* NFS_THISCALL FindByField0c_44b430(void* self, const void* key);
}  // namespace nfs::anim

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float literal of the original, named by the address it sits at.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A string literal of the original, likewise.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The step every list in this file takes: the word holds the address of a
// member four bytes into the node, and the walk works on the node.
unsigned char* NodeOf(unsigned char* member) {
    return member != nullptr ? member - 4 : nullptr;
}

// The original's two-step `rep stos` written as itself. Spelled as a loop or
// handed to __builtin_memset, GCC at -O3 turns the run into a call to memset,
// a call the original does not make.
void FillBytesZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned words = count >> 2;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(words)
                     : "a"(0u)
                     : "memory");
    unsigned bytes = count & 3u;
    __asm__ volatile("rep stosb"
                     : "+D"(cursor), "+c"(bytes)
                     : "a"(0u)
                     : "memory");
}

}  // namespace

// 0x00447F50. The flag word of a play command spelled out into `text`, which
// is cleared to `size` bytes first and then appended to once per set bit. Each
// append is the same four-argument call -- destination, "%s%s,", the text so
// far, the name -- so the comma-separated list grows in place. The closing
// ")" goes on whether or not anything came before it.
//
// The bits are tested as `bl`, `bl` sign and `bh`, which is the low sixteen of
// the word and nothing above it.
int NFS_STDCALL DescribeFlags_447f50(unsigned flags, char* text, unsigned size) {
    FillBytesZero(text, size);

    const char* const separator = Text(NFS_AT(rdata_008934BC));
    if ((flags & 0x8u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_008936CC)));
    }
    if ((flags & 0x10u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_008936B0)));
    }
    if ((flags & 0x20u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_0089369C)));
    }
    if ((flags & 0x40u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_00893688)));
    }
    if ((flags & 0x80u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_0089366C)));
    }
    if ((flags & 0x100u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_00893650)));
    }
    if ((flags & 0x200u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_00893634)));
    }
    if ((flags & 0x400u) != 0u) {
        str::Format(text, separator, text, Text(NFS_AT(rdata_00893610)));
    }
    return str::Format(text, separator, text, Text(NFS_AT(rdata_008933E8, 0x14)));
}

// 0x00448420. The length of the ring at +0x34, asked for by handing the ring
// walker a null node -- the answer for a null is the size, which is what the
// call site wants. Two shutdown words above the object suppress it: with
// either set the answer is -1 and the ring is not touched at all.
unsigned NFS_THISCALL Count_448420(void* self) {
    if (Global<unsigned>(NFS_AT(bss_009260D8)) != 0u ||
        Global<unsigned char>(NFS_AT(data_0090D9EC)) != 0u) {
        return 0xffffffffu;
    }
    return stl::RingPositionOf(static_cast<unsigned char*>(self) + 0x34,
                               nullptr);
}

// 0x004487B0. The node held at +0x04 taken out of its ring, and the node
// itself answered -- four bytes below the member the ring stores, which is
// the whole object.
void* NFS_THISCALL UnlinkHeld_4487b0(void* self) {
    unsigned char* const member = At<unsigned char*>(self, 0x4);
    unsigned char* const next = At<unsigned char*>(member, 0x0);
    unsigned char* const previous = At<unsigned char*>(member, 0x4);
    At<unsigned char*>(previous, 0x0) = next;
    At<unsigned char*>(next, 0x4) = previous;
    return member - 4;
}

// 0x00448CE0 and 0x00448CF0, slots 3 and 4 of vtable_008936E8. The owner sits
// at +0x04 and carries two parallel tables; the index is not checked.
template <unsigned Table>
unsigned NFS_THISCALL ElementAt(void* self, int index) {
    void* const owner = At<void*>(self, 0x4);
    return At<const unsigned*>(owner, Table)[index];
}

// 0x00448D00, slot 2 of the same vtable. The name is looked up in the owner's
// sorted name table and the answer indexes the table at +0x10; a miss answers
// nought rather than the element at -1.
//
// Use the animation registry lookup directly (0x0048E420).
unsigned NFS_THISCALL ElementByName_448d00(void* self, const char* name) {
    void* const owner = At<void*>(self, 0x4);
    const int index = anim::FindName_48e420(owner, name);
    if (index == -1) {
        return 0u;
    }
    return At<const unsigned*>(owner, 0x10)[index];
}





// 0x00448EB0. Every name of every registered controller run through the string
// hash, the answers thrown away -- the hash keeps a table of its own and this
// fills it.
//
// The registry is the circular list whose head word is at 0x0090DB24 and whose
// sentinel is the address of that word less four. The barrier is on the head
// address rather than on the sentinel: at -O3 GCC would otherwise fold the
// subtraction and name 0x0090DB20, an address the original never mentions.
void DumpAnimBanks() {
    unsigned char* const head = ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_0090DB24));
    const unsigned char* const sentinel = head - 4;

    unsigned char* node = NodeOf(*reinterpret_cast<unsigned char**>(head));
    while (node != sentinel) {
        void* const owner = At<void*>(node, 0x18);
        if (owner != nullptr) {
            const int count = At<int>(owner, 0x4);
            const char* const* const names =
                At<const char* const*>(owner, 0x14);
            for (int i = 0; i < count; ++i) {
                str::Hash(names[i]);
            }
        }
        node = NodeOf(At<unsigned char*>(node, 0x4));
    }
}

// 0x00448F20. The same walk asking a question: the first name in the registry
// whose hash is `hash`, handed back as the owner it belongs to and its index
// within that owner. One on a hit, nought on a miss, and neither output is
// written on a miss.
int FindNameByHash_448f20(unsigned hash, void** owner, int* index) {
    unsigned char* const head = ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_0090DB24));
    const unsigned char* const sentinel = head - 4;

    unsigned char* node = NodeOf(*reinterpret_cast<unsigned char**>(head));
    while (node != sentinel) {
        void* const holder = At<void*>(node, 0x18);
        if (holder != nullptr) {
            const int count = At<int>(holder, 0x4);
            const char* const* const names =
                At<const char* const*>(holder, 0x14);
            for (int i = 0; i < count; ++i) {
                if (str::Hash(names[i]) == hash) {
                    *owner = holder;
                    *index = i;
                    return 1;
                }
            }
        }
        node = NodeOf(At<unsigned char*>(node, 0x4));
    }
    return 0;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Distance3Fn = decltype(::nfs::math::Distance3);

// 0x004491E0. The nearest live node of a named kind, by distance plus a
// penalty for how far its heading is from the one asked for.
//
// The key selects a slot in the pair table at +0xC9C, whose second word is an
// index into the twenty-one names of 0x008930B0 laid out twenty-eight bytes
// apart. The name is hashed, the list behind 0x009AA494 is rebuilt for that
// hash by the call whose answer is discarded, and the walk then scores every
// node carrying the hash.
//
// Two things about the score. The heading lives in sixteen bits and wraps, so
// the difference is taken both ways round and the shorter one kept -- that is
// what the `cmp ax,0x8000` decides. And the penalty is rounded to a float
// before it is added, which is why it is held in a `float` here while the sum
// stays at the register's own width: the original stores it to a stack slot
// and adds the slot.
//
// `matches` counts the nodes carrying the hash, not the ones accepted, and it
// is handed out at the moment of acceptance -- so what the caller gets is the
// position of the winner among them.
void* NFS_THISCALL CAnimCandidateData_GetClosestMarker(void* self, unsigned key,
                                      const float* origin, int* matched,
                                      float* score, int heading) {
    const int slots = At<int>(self, 0x14);
    if (slots <= 0) {
        return nullptr;
    }

    int slot = 0;
    const unsigned* entry = &At<unsigned>(self, 0xc9c);
    while (*entry != key) {
        ++slot;
        entry += 2;
        if (slot >= slots) {
            return nullptr;
        }
    }

    // `mov eax,[ecx+eax*8+0xca0]` reads the pair's second word in place. It is
    // not a pointer parked at +0xCA0 and indexed: reading it as one put the
    // field's own value into the base register and faulted at 0xC + 0x1A*8.
    const int which = At<int>(self, 0xca0u + static_cast<unsigned>(slot) * 8u);
    const auto* const record = FindCameraMomentRecord(which);
    if (record == nullptr || record->name[0] == '\0') {
        return nullptr;
    }

    const unsigned hash = str::Hash(record->name);
    world::CountNodes_727170(nullptr, reinterpret_cast<const void*>(hash));

    auto* const sentinel = world::StreamedRecordRing::Head();
    void* node = sentinel->next;
    float best = -1.0f;
    int matches = 0;
    void* found = nullptr;

    while (node != sentinel) {
        if (At<unsigned>(node, 0x8) == hash) {
            const unsigned stored = At<unsigned short>(node, 0x20);
            unsigned difference = stored - static_cast<unsigned>(heading);
            if (static_cast<unsigned short>(difference) > 0x8000u) {
                difference = static_cast<unsigned>(heading) - stored;
            }
            const int span = static_cast<unsigned short>(difference);

            const float penalty = static_cast<long double>(span) *
                                  Constant(NFS_AT(sharedFixed16Unit)) *
                                  Constant(NFS_AT(data_008EC210));
            const long double total =
                static_cast<long double>(::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(
                    &At<const float>(node, 0x10), origin)) +
                penalty;

            if (found == nullptr || total < best) {
                best = static_cast<float>(total);
                found = node;
                if (matched != nullptr) {
                    *matched = matches;
                }
                if (score != nullptr) {
                    *score = static_cast<float>(total);
                }
            }
            ++matches;
        }
        node = At<void*>(node, 0x0);
    }
    return found;
}

// 0x00449930. The word at the front of a record mapped down by one, and by
// two if the first step did not land on nought. Written as the original
// spells it: two decrements and a branch between them, not a subtraction.
int Kind_449930(const void* record) {
    int value = At<int>(record, 0x0) - 1;
    if (value != 0) {
        --value;
    }
    return value;
}

// 0x0044A160. The two fields the owner at +0x14 keeps for a running clip put
// back to nought. The owner itself comes back in eax whether or not there was
// one, so it is answered here too.
void* NFS_THISCALL ClearOwnerClip_44a160(void* self) {
    void* const owner = At<void*>(self, 0x14);
    if (owner != nullptr) {
        At<unsigned>(owner, 0x10) = 0u;
        At<unsigned>(owner, 0x64) = 0u;
    }
    return owner;
}

// 0x0044A170. The clip's position, either as it stands or divided by the clip
// length in the same units -- the flag decides. With no owner the answer is
// the nought that sits at 0x00890968.
//
// The answer is a `long double` because that is how the original hands it
// over: the quotient is left on the x87 stack at full width and never written
// to memory, so rounding it to a float here would part company with it in the
// last bits.
long double NFS_THISCALL Progress_44a170(void* self, unsigned char scaled) {
    void* const owner = At<void*>(self, 0x14);
    if (owner == nullptr) {
        return Constant(NFS_AT(sharedFloatZero));
    }
    if (scaled == 0u) {
        return At<float>(owner, 0x64);
    }
    return (At<float>(owner, 0x64) *
            static_cast<long double>(Constant(NFS_AT(sharedFloatOneThirtieth)))) /
           (At<float>(owner, 0x5c) *
            static_cast<long double>(At<float>(owner, 0x40)));
}

// 0x0044A6B0. The +0x0C field of the first node of the ring at +0x04, or
// nought when the ring is empty. The stack argument is taken and never read;
// dropping it would change what the caller leaves behind.
void* NFS_THISCALL FirstField0c_44a6b0(void* self, void*) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x4;
    unsigned char* const node =
        NodeOf(*reinterpret_cast<unsigned char**>(head));
    if (node != head - 4) {
        return At<void*>(node, 0xc);
    }
    return nullptr;
}

// 0x0044A6E0, 0x0044A780, 0x0044A7B0, 0x0044A8B0, 0x0044A8F0 and 0x0044A920.
// Six questions about one entry of the ring at +0x04, all asked through the
// same lookup at 0x0044A670.
//
// The lookup is thiscall and none of the six loads ecx before calling it: the
// object is theirs and it goes straight through. That is what makes all six
// thiscall themselves even though not one of them touches a field of `self`.
int NFS_THISCALL DepthOf_44a6e0(void* self, const void* wanted) {
    void* const node = anim::FindByField_44a670(self, wanted);
    if (node == nullptr) {
        return -1;
    }
    return At<int>(At<void*>(At<void*>(node, 0x10), 0x10), 0x18);
}

bool NFS_THISCALL Field20Of_44a780(void* self, const void* wanted,
                                   unsigned* value) {
    void* const node = anim::FindByField_44a670(self, wanted);
    if (node == nullptr) {
        return false;
    }
    *value = At<unsigned>(node, 0x20);
    return true;
}

bool NFS_THISCALL Holds_44a7b0(void* self, const void* wanted) {
    return anim::FindByField_44a670(self, wanted) != nullptr;
}

template <int State>
bool NFS_THISCALL StateIs(void* self, const void* wanted) {
    void* const node = anim::FindByField_44a670(self, wanted);
    if (node == nullptr) {
        return false;
    }
    return At<int>(node, 0x1c) == State;
}

// 0x0044AA10 and 0x0044AA70. The same question about the whole ring at +0x04:
// one if it holds at least one entry and every entry is in the given state.
//
// Both flags are kept the way the original keeps them. `any` is set on every
// entry rather than once, and `all` is only ever written when an entry fails,
// so the walk does not stop early and the answer is the conjunction at the
// end.
template <int State>
int NFS_THISCALL AllAre(void* self) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x4;
    const unsigned char* const sentinel = head - 4;

    bool any = false;
    bool all = true;
    unsigned char* node = NodeOf(*reinterpret_cast<unsigned char**>(head));
    while (node != sentinel) {
        const bool matches = At<int>(node, 0x1c) == State;
        any = true;
        if (!matches) {
            all = false;
        }
        node = NodeOf(At<unsigned char*>(node, 0x4));
    }
    return (any && all) ? 1 : 0;
}



// 0x0044AD80. A constructor over three fields; the second argument is read as
// a byte and widened, and the third slot the caller leaves is four bytes wide
// all the same.
void* NFS_THISCALL Construct_44ad80(void* self, void* owner,
                                    unsigned char kind) {
    At<unsigned>(self, 0x00) = NFS_AT(scenePropertyDispatch, 4);
    At<void*>(self, 0x0c) = owner;
    At<unsigned>(self, 0x10) = kind;
    return self;
}

// 0x0044B280. The registered controller whose name hashes to `hash`, over the
// circular list whose sentinel is the address of its own head word at
// 0x0090DB00. A node with no name is stepped over rather than hashed.



// 0x0044B580. One controller looked up in the current set, wound to `amount`
// if that is not below nought, and then started in one of three ways. The two
// flags are read as bytes and the later one wins.
//
// The original reaches all three starts by a jump; the winding call is a
// thiscall on the object the lookup answered, which is also what carries the
// object into the jump.
void Start_44b580(const void* key, float amount, unsigned char first,
                  unsigned char second) {
    void* const owner = ::nfs::anim::WorldAnimationPlayer().field_0C;
    if (owner == nullptr) {
        return;
    }
    void* const node = anim::FindByField0c_44b430(owner, key);
    if (node == nullptr) {
        return;
    }

    if (!(amount < Constant(NFS_AT(sharedFloatZero)))) {
        static_cast<CWorldAnimEntityTree*>(node)->SetTime(std::bit_cast<unsigned>(amount));
    }

    if (second != 0u) {
        static_cast<CWorldAnimEntityTree*>(node)->Stop();
        return;
    }
    if (first != 0u) {
        static_cast<CWorldAnimEntityTree*>(node)->Pause();
        return;
    }
    static_cast<CWorldAnimEntityTree*>(node)->Play();
}

// 0x0044BA00. The playback half of a controller put back to its idle values:
// everything nought except the two rates at +0x40 and +0x5C, which are one.
// The one is written as its bit pattern, which is how the original carries it.


// 0x0044BAB0. The playback head moved to `at`. With bit 0x10 of the flag word
// clear that is all that happens; with it set the end of the clip is worked
// out -- from the frame count when bit 0x40 is set, from the stored length
// otherwise -- and a head past that end is folded back over it and the
// finished mark set.
//
// The fold is written as the original spells it, `end - (at - end)`, and not
// as twice the end less the head: both differences are taken at the register's
// own width and only the answer is rounded on its way into the field.


}  // namespace nfs::anim

NFS_BIND_CODE(0x00447f50, nfs::anim::DescribeFlags_447f50);
NFS_DIAGNOSTIC_CODE(0x00447f50, nfs::anim::DescribeFlags_447f50);
NFS_BIND_CODE(0x00448420, nfs::anim::Count_448420);
NFS_DIAGNOSTIC_CODE(0x00448420, nfs::anim::Count_448420);
NFS_BIND_CODE(0x004487b0, nfs::anim::UnlinkHeld_4487b0);
NFS_DIAGNOSTIC_CODE(0x004487b0, nfs::anim::UnlinkHeld_4487b0);
NFS_BIND_CODE(0x00448ce0, nfs::anim::ElementAt<0x10>);
NFS_DIAGNOSTIC_CODE(0x00448ce0, nfs::anim::ElementAt<0x10>);
NFS_BIND_CODE(0x00448cf0, nfs::anim::ElementAt<0x14>);
NFS_DIAGNOSTIC_CODE(0x00448cf0, nfs::anim::ElementAt<0x14>);
NFS_BIND_CODE(0x00448d00, nfs::anim::ElementByName_448d00);
NFS_DIAGNOSTIC_CODE(0x00448d00, nfs::anim::ElementByName_448d00);
NFS_BIND_CODE(0x00448eb0, nfs::anim::DumpAnimBanks);
NFS_DIAGNOSTIC_CODE(0x00448eb0, nfs::anim::DumpAnimBanks);
NFS_BIND_CODE(0x00448f20, nfs::anim::FindNameByHash_448f20);
NFS_DIAGNOSTIC_CODE(0x00448f20, nfs::anim::FindNameByHash_448f20);
NFS_BIND_CODE(0x004491e0, nfs::anim::CAnimCandidateData_GetClosestMarker);
NFS_DIAGNOSTIC_CODE(0x004491e0, nfs::anim::CAnimCandidateData_GetClosestMarker);
NFS_BIND_CODE(0x00449930, nfs::anim::Kind_449930);
NFS_DIAGNOSTIC_CODE(0x00449930, nfs::anim::Kind_449930);
NFS_BIND_CODE(0x0044a160, nfs::anim::ClearOwnerClip_44a160);
NFS_DIAGNOSTIC_CODE(0x0044a160, nfs::anim::ClearOwnerClip_44a160);
NFS_BIND_CODE(0x0044a170, nfs::anim::Progress_44a170);
NFS_DIAGNOSTIC_CODE(0x0044a170, nfs::anim::Progress_44a170);
NFS_BIND_CODE(0x0044a6b0, nfs::anim::FirstField0c_44a6b0);
NFS_DIAGNOSTIC_CODE(0x0044a6b0, nfs::anim::FirstField0c_44a6b0);
NFS_BIND_CODE(0x0044a6e0, nfs::anim::DepthOf_44a6e0);
NFS_DIAGNOSTIC_CODE(0x0044a6e0, nfs::anim::DepthOf_44a6e0);
NFS_BIND_CODE(0x0044a780, nfs::anim::Field20Of_44a780);
NFS_DIAGNOSTIC_CODE(0x0044a780, nfs::anim::Field20Of_44a780);
NFS_BIND_CODE(0x0044a7b0, nfs::anim::Holds_44a7b0);
NFS_DIAGNOSTIC_CODE(0x0044a7b0, nfs::anim::Holds_44a7b0);
NFS_BIND_CODE(0x0044a8b0, nfs::anim::Holds_44a7b0);
NFS_DIAGNOSTIC_CODE(0x0044a8b0, nfs::anim::Holds_44a7b0);
NFS_BIND_CODE(0x0044a8f0, nfs::anim::StateIs<0>);
NFS_DIAGNOSTIC_CODE(0x0044a8f0, nfs::anim::StateIs<0>);
NFS_BIND_CODE(0x0044a920, nfs::anim::StateIs<1>);
NFS_DIAGNOSTIC_CODE(0x0044a920, nfs::anim::StateIs<1>);
NFS_BIND_CODE(0x0044aa10, nfs::anim::AllAre<0>);
NFS_DIAGNOSTIC_CODE(0x0044aa10, nfs::anim::AllAre<0>);
NFS_BIND_CODE(0x0044aa70, nfs::anim::AllAre<1>);
NFS_DIAGNOSTIC_CODE(0x0044aa70, nfs::anim::AllAre<1>);
NFS_BIND_CODE(0x0044ad80, nfs::anim::Construct_44ad80);
NFS_DIAGNOSTIC_CODE(0x0044ad80, nfs::anim::Construct_44ad80);
NFS_BIND_CODE(0x0044b580, nfs::anim::Start_44b580);
NFS_DIAGNOSTIC_CODE(0x0044b580, nfs::anim::Start_44b580);
