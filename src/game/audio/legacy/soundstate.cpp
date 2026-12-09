#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/vehicle/eax_car.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/effects/eaxaemsmanager.h"
#include "game/audio/legacy/stsnddataloadparams.h"
#include "game/audio/legacy/class_00896a30.h"
#include "game/audio/legacy/class_00896fa8.h"
#include "game/attrib/legacy/sound_collisionevent.h"
#include "game/audio/legacy/class_00896860.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int SpeakerCount_81b190();
}  // namespace nfs::audio



// The run from 0x004AE190 to 0x004B0AB0: leaves and near-leaves out of the
// block that sits between the sound-pause tables and the lap-record records.
//
// They do not form a subsystem. What holds them together is their shape -- a
// handful of loads, one branch, at most a call or two -- and their address
// range. Each body is read off the disassembler on its own; the two table
// lookups at 0x004AF050 and 0x004AF070 are kept separate because their field
// lists differ.
//
// Where a callee is already ours it is called by name and declared below with
// the convention its definition carries; a declaration that drops NFS_THISCALL
// links silently and moves the caller's frame by four bytes, which is what
// make decls exists for. Where the callee is still the game's, the address is
// used through OriginalAt with the convention read out of its prologue.

namespace nfs::attrib {
void* DefaultValuePtr(unsigned size);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib

namespace nfs::math {
long double Distance3(const float* a, const float* b);
}  // namespace nfs::math

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::audio {
// Bodies in leaves16.cpp, leaves17.cpp and registrar.cpp. Called by name:
// an OriginalAt onto an address we have hooked comes straight back to us.
void* NFS_THISCALL FindByField10_4d9680(void* self, void* key);
}  // namespace nfs::audio

namespace nfs::leaf18 {
// audio/findtagged.cpp: the walk over the chain at self+0x24. It was reached
// here by address until that batch went in; the address carries our own jump
// now, and an OriginalAt on it would come back to this file instead of
// reaching the original.
void* NFS_THISCALL FindTagged_4d92a0(void* self, int key);
}  // namespace nfs::leaf18

namespace nfs::audio {

// 0x004EB610, thiscall: the base constructor, vtable 0x00899090. Ours now, in
// statector.cpp, so it is called by name rather than reached through
// OriginalAt -- OriginalAt on an address we replaced comes back to us instead
// of reaching the game, which is what make abi refuses. The convention has to
// be repeated on the declaration: GCC does not mangle it, so a declaration
// that drops NFS_THISCALL links silently and passes this on the stack.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004D9680, thiscall with one stack argument: walk the singly linked list at
// self+0x10 (next at +0x04) for the node whose word at +0x10 is the key, or
// null. Not restored, so it is reached by address.
void* Node_4d9680(void* self, int key) {
    return audio::FindByField10_4d9680(self, reinterpret_cast<void*>(key));
}

// 0x004D92A0, thiscall with one stack argument: the same walk over the list at
// self+0x24, matching bits 4..10 of the node's word at +0x20. Ours now, so it
// goes by name.
void* Node_4d92a0(void* self, int key) {
    return ::nfs::leaf18::FindTagged_4d92a0(self, key);
}


// 0x004D9300, thiscall with one stack argument: store the word at +0x1C, raise
// the flag at +0x38 and run two rounds of virtual calls over the list at +0x20.
int Notify_4d9300(void* self, unsigned value) {
    return ::nfs::CodeAt<int NFS_THISCALL(void*, unsigned)>(0x004d9300u)(self,
                                                                     value);
}


// 0x004F4AF0, thiscall: walk both lists at +0x24 and +0x20, calling vtable
// slot 0x2C on every node and clearing the sixty-four bytes each one owns.
void Clear_4f4af0(void* self) {
    ::nfs::CodeAt<void NFS_THISCALL(void*)>(0x004f4af0u)(self);
}

// 0x00728430 is not this one: 0x007283D0 is thiscall with one stack argument
// and gives the block back to the heap after walking the ring at +0x844+0x28.
void Recycle_7283d0(void* self, void* block) {
    ::nfs::world::ReleaseTrackUserMemory(self, block);
}

// 0x0081A980, cdecl with one argument: unloads an AEMS sound bank by handle
// (answers -10, -8 or 0; this caller drops the answer).
void Close_81a980(int handle) {
    ::nfs::audio::AudioModuleRegistry::Release(static_cast<unsigned>(handle));
}

// 0x0081B190, cdecl with no arguments: the CRT flush-all, whose answer is the
// count it wrote or a negative error.
int FlushAll_81b190() { return ::nfs::Named<int()>(&::nfs::audio::SpeakerCount_81b190)(); }


// The table of eight-bit-slot objects the three lookups below share.
void* const* SlotTable() {
    return reinterpret_cast<void* const*>(NFS_AT_INT(bss_00911F60));
}

}  // namespace

// ------------------------------------------------------------ small leaves --

// 0x004AE190. Whether two eight-byte keys are equal, word by word. The first
// mismatch answers with al alone, which is the width the answer is read at.
bool NFS_THISCALL Equals_4ae190(void* self, void* other) {
    if (At<unsigned>(other, 0x0) != At<unsigned>(self, 0x0)) {
        return false;
    }
    return At<unsigned>(other, 0x4) == At<unsigned>(self, 0x4);
}

// 0x004AE6B0. Hang vtable 0x00896860 on the object and clear its two words.
void* NFS_THISCALL Construct_4ae6b0(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00896860*>(self);
    obj->field_0 = reinterpret_cast<void*>(NFS_AT_INT(rdata_00896860));
    obj->field_4 = 0;
    obj->field_8 = 0;
    return self;
}

// 0x004AE810. The name of a pause reason. The original adds one to the
// argument and reads a thirteen-entry jump table, so -1 is the first case and
// anything outside [-1, 11] -- the comparison is unsigned -- answers
// "UNKNOWN PAUSE REASON". Slot 8 of the table points at that answer too.
//
// The strings are the image's own: taking them from anywhere else would put a
// second copy of each in the module and hide the addresses from make consts.
const char* PauseReasonName_4ae810(int reason) {
    const unsigned index = static_cast<unsigned>(reason) + 1;
    if (index > 0xc) {
        return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089689C));
    }
    switch (index) {
        case 0:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969A0));
        case 1:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089698C));
        case 2:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_00896974));
        case 3:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089695C));
        case 4:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_00896940));
        case 5:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089692C));
        case 6:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_00896918));
        case 7:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_00896908));
        case 9:  return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008968F4));
        case 10: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008968E4));
        case 11: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008968CC));
        case 12: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008968B4));
        default: break;
    }
    return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089689C));
}

// 0x004AF4F0. The same shape over four names, "???" for anything past three.
const char* LayerName_4af4f0(unsigned kind) {
    if (kind > 3) {
        return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969BC, 0x10));
    }
    switch (kind) {
        case 0: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969E8));
        case 1: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969E0));
        case 2: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969D8));
        case 3: return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969D0));
        default: break;
    }
    return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008969BC, 0x10));
}

// 0x004AE8D0. Clear the caller's word, but only while the byte at +0x10 of the
// object behind 0x00911FA8 is set.
void g_AdjustVolPause(int* out) {
    if (At<unsigned char>(NFS_OBJ(bss_00911FA8, .field_00), 0x10) == 0) {
        return;
    }
    *out = 0;
}

// 0x004AE990. Take the pointer at +0x4C and leave the slot empty. An empty
// slot answers null without writing anything, which is the branch the original
// takes to reach `mov eax,edx` on an already zeroed edx.
void* NFS_THISCALL Take4c_4ae990(void* self) {
    void* const value = At<void*>(self, 0x4c);
    if (value == nullptr) {
        return nullptr;
    }
    At<void*>(self, 0x4c) = nullptr;
    return value;
}

// 0x004AEA70. The field at +0x14 of the slot the index names, or null.
void* EAXSound_GetStateRefCount(unsigned slot) {
    void* const entry = SlotTable()[slot];
    if (entry == nullptr) {
        return nullptr;
    }
    return At<void*>(entry, 0x14);
}

// 0x004AEAA0. Resolve a packed key against the slot table: bits 16..23 pick the
// slot, bits 11..15 a node inside it, bits 4..10 a node inside that one.
//
// Three things about the original are kept. A slot that is empty answers the
// running best, which is still null, through the common tail; a first lookup
// that misses returns through a ret of its own, so the answer is that lookup's
// null rather than the tail's. The middle test demands exactly 0x40000000 in
// the top three bits, and the slot is read a second time afterwards -- a second
// read, not one that can differ.
void* NFS_STDCALL Lookup_4aeaa0(unsigned key) {
    const unsigned slot = (key >> 16) & 0xff;
    void* const table = SlotTable()[slot];
    if (table == nullptr) {
        return nullptr;
    }

    const int branch = (static_cast<int>(key) >> 11) & 0x1f;
    if (Node_4d9680(table, branch) == nullptr) {
        return nullptr;
    }
    if ((key & 0xe0000000u) != 0x40000000u) {
        return nullptr;
    }

    void* const again = SlotTable()[slot];
    const int leaf = (static_cast<int>(key) >> 4) & 0x7f;
    return Node_4d92a0(Node_4d9680(again, branch), leaf);
}

// 0x004AF050, 0x004AF070. The same lookup against a single object rather than
// the table: the one behind 0x00911F68 and the one behind 0x00911F6C. The
// original tail-jumps into 0x004D9680, so a missing object answers null through
// a ret of its own.
void* NFS_THISCALL EAXSound_GetPlayerTunerCar(void* /*self*/, int key) {
    void* const table = NFS_OBJ(bss_00911F68);
    if (table == nullptr) {
        return nullptr;
    }
    return Node_4d9680(table, key);
}

void* NFS_STDCALL Lookup_4af070(int key) {
    void* const table = NFS_OBJ(bss_00911F6C);
    if (table == nullptr) {
        return nullptr;
    }
    return Node_4d9680(table, key);
}

// ------------------------------------------------------------ the counters --

// 0x004AEBD0. One of six readings of the block at +0x24, scaled by the 32767 at
// 0x008969BC and truncated toward zero.
//
// Kind 0 takes the block's first float alone; the rest take a later field times
// the first squared. The products stay at the register's own width -- the whole
// chain is on the x87 stack in the original and only the truncation leaves it --
// which is why the accumulator is a long double. Kinds 5 and 6 share a table
// slot, an empty block answers zero and anything past six answers 0x7FFF.
int NFS_THISCALL Scaled_4aebd0(void* self, unsigned kind) {
    const float* const block = At<const float*>(self, 0x24);
    if (block == nullptr) {
        return 0;
    }
    if (kind > 6) {
        return 0x7fff;
    }

    const float scale = NFS_OBJ(rdata_008969BC, .field_00);
    if (kind == 0) {
        return static_cast<int>(
            static_cast<long long>(static_cast<long double>(block[0]) * scale));
    }

    unsigned offset = 0x18;
    if (kind == 1) {
        offset = 0x4;
    } else if (kind == 2) {
        offset = 0xc;
    } else if (kind == 3) {
        offset = 0x8;
    } else if (kind == 4) {
        offset = 0x10;
    }

    const long double value =
        static_cast<long double>(block[offset / 4]) * block[0] * block[0];
    return static_cast<int>(static_cast<long long>(value * scale));
}

// 0x004AECB0. Point the object at a block, publish that block's word at +0x1C
// as the global at 0x008EE564, and put the scaled truncation of it at
// 0x008EE568.
//
// The word goes to memory as an integer and is read back as a float from the
// same global -- the original writes it with mov and loads it with fld -- so
// the round trip through 0x008EE564 is kept rather than folded away. The answer
// is what 0x007C4B80 left in eax; ten call sites reach this and the nearest of
// them overwrites eax at once, but the value is carried out all the same.
int NFS_THISCALL Bind_4aecb0(void* self, void* block, unsigned value) {
    At<void*>(self, 0x24) = block;
    ::nfs::StoreWordAt(NFS_AT_INT(data_008EE564), At<unsigned>(block, 0x1c));

    const int scaled = static_cast<int>(
        static_cast<long long>(static_cast<long double>(
                                   NFS_OBJ(data_008EE564)) *
                               NFS_OBJ(rdata_008969BC, .field_00)));
    Global<int>(NFS_AT(data_008EE568)) = scaled;
    Global<unsigned>(NFS_AT(data_008EE5B8)) = value;
    return scaled;
}

// 0x004AFFC0. The curve at 0x008F1550 read at half the second argument and
// multiplied into the first, the product shifted down fifteen places.
//
// The index is clamped into [0, 0x400] before halving, and a non-positive
// second argument does not merely clamp to zero: the original replaces it with
// a literal zero and still runs the halving idiom on it, which is why the
// clamped value is taken into a local rather than folded into the index.
int Scale_4affc0(int value, int position) {
    int clamped = position;
    if (clamped <= 0) {
        clamped = 0;
    } else if (clamped > 0x400) {
        clamped = 0x400;
    }

    return (gainCurveStorage.tables.shape[clamped / 2] * value) >> 15;
}


// 0x004AF380. Take a block of the size the second argument names, with flags
// 0x1040, and remember it at 0x00912088. The first argument is not read at all;
// it is on the stack because the caller puts it there.
void* Allocate_4af380(unsigned, unsigned size) {
    void* const block = memory::HeapAlloc(size, 0x1040);
    Global<void*>(NFS_AT(bss_00912088)) = block;
    return block;
}


// 0x004AF440. While the depth at 0x008EE348 is still positive nothing happens
// and the depth itself is what stays in eax; at zero the word at 0x0091206C is
// cleared and the CRT's flush-all runs, its answer carried out by the tail jump.
int Flush_4af440() {
    const int depth = NFS_OBJ(iceManagerStorage, .field_28);
    if (depth > 0) {
        return depth;
    }
    if (NFS_OBJ(bss_0091206C, .field_00) != 0) {
        NFS_OBJ(bss_0091206C, .field_00) = 0;
    }
    return FlushAll_81b190();
}


// -------------------------------------------------------- the field stores --

// 0x004AFA20. Message one raises the byte at +0x124 and answers zero; anything
// else goes on to the common handler with its three words untouched. In vtable
// 0x00896FA8, three times over -- slots 17, 37 and 57.
int NFS_THISCALL Handle_4afa20(void* self, unsigned message, unsigned first,
                               unsigned second) {
    auto* const obj = static_cast<::nfs::audio::Class_00896FA8*>(self);
    if (message == 1) {
        obj->field_124 = 1;
        return 0;
    }
    return audio::EaxCar::HandleMessage(static_cast<int>(message), first, second);
}

// 0x004AFA50. Let go of what the object holds at +0x34 and lower the byte at
// +0x124. An empty +0x34 does neither. In vtable 0x00896FA8, slot 5.
void NFS_THISCALL Detach_4afa50(void* self, unsigned value) {
    auto* const obj = static_cast<::nfs::audio::Class_00896FA8*>(self);
    if (obj->field_34 == nullptr) {
        return;
    }
    static_cast<audio::EaxCar*>(self)->Update(reinterpret_cast<void*>(value));
    obj->field_124 = 0;
}

// 0x004AFB20. Store the word at +0x34, lower the byte at +0x44 and hand the
// same word to 0x004D9300, whose answer the original's tail jump carries out.
// In vtable 0x00896A14, slot 10.
int NFS_THISCALL Store34_4afb20(void* self, unsigned value) {
    auto* const obj = static_cast<::nfs::audio::Class_00896A30*>(self);
    obj->field_34 = value;
    obj->field_44 = 0;
    return Notify_4d9300(self, value);
}

// 0x004AFB40. Clear both lists and the slot at +0x34. Always true. In vtable
// 0x00896A14, slot 14.
bool NFS_THISCALL Reset_4afb40(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00896A30*>(self);
    Clear_4f4af0(self);
    obj->field_34 = 0;
    return true;
}

// 0x004AFE40. Take the string attribute 0xBEC30F42 off the owner and, when it
// is there and not empty, keep it at +0xF8 with bit 9 of the flags at +0xEC and
// the byte at +0xFC. A missing attribute falls back on the sixteen-byte default
// record, whose string field is the one that is then tested.
void NFS_THISCALL LoadName_4afe40(void* self, void* owner) {
    auto* const obj = static_cast<::nfs::attrib::Sound_CollisionEvent*>(self);
    void* record = attrib::GetValuePtr(owner, 0xbec30f42u, 0);
    if (record == nullptr) {
        record = attrib::DefaultValuePtr(0x10);
    }

    const char* const text = At<const char*>(record, 0xc);
    if (text == nullptr) {
        return;
    }
    if (text[0] == 0) {
        return;
    }

    At<const char*>(self, 0xf8) = text;
    obj->field_ec |= 0x200;
    obj->field_fc = 1;
}

// 0x004AFED0. The flag bit a record's key at +0x08 stands for, zero for a key
// that is not one of the nine. The original sorts the keys with a tree of
// unsigned compares; the values it answers with are what the tree carries.
int Sound_GetCollisionDescription(void* record) {
    switch (At<unsigned>(record, 0x8)) {
        case 0x15562639u: return 0x100;
        case 0x047645fbu: return 0x400;
        case 0x32cce9f5u: return 0x20;
        case 0x336fcacfu: return 0x10;
        case 0x3e275e32u: return 0x4;
        case 0x57f6e227u: return 0x2;
        case 0x8fe44dfeu: return 0x40;
        case 0xd5add1aau: return 0x80;
        case 0xfdc476a6u: return 0x8;
        default: break;
    }
    return 0;
}

// ---------------------------------------------------- the three-slot rings --

// 0x004B0430, 0x004B0460. Clear three twenty-eight-byte slots at +0x14, +0x30
// and +0x4C. The first also clears the header at +0x00; the second leaves the
// header alone and writes its second argument into +0x00 instead. Both answer
// the object.
void* NFS_THISCALL Construct_4b0430(void* self) {
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;

    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x30) = 0;

    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x4c) = 0;

    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    return self;
}

void* NFS_THISCALL Construct_4b0460(void* self, unsigned, unsigned value) {
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;

    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x30) = 0;

    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x4c) = 0;

    At<unsigned>(self, 0x00) = value;
    return self;
}

// ---------------------------------------------------------- by the distance --

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Distance3Fn = decltype(::nfs::math::Distance3);

// 0x004B0870. The last of the nodes in the list behind 0x00911F70 whose object
// stands within 32767 of the point at 0x00914560, or null.
//
// It is the last and not the nearest: the running best is overwritten every
// time the test passes and no distance is kept. The comparison is written the
// way the fnstsw pair reads it -- an unordered result takes the branch that
// skips the node -- and the count at +0x14 is read again on every step, which
// is what the loop condition does here.
void* FindWithin_4b0870() {
    void* const list = NFS_OBJ(bss_00911F70);
    void* best = nullptr;

    for (int i = 0; i < At<int>(list, 0x14); ++i) {
        void* const node = Node_4d9680(list, i);
        if (At<unsigned char>(node, 0x38) == 0) {
            continue;
        }

        void* const object = At<void*>(node, 0x34);
        const float distance = ::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(
            reinterpret_cast<const float*>(NFS_AT_INT(bss_00914560)),
            reinterpret_cast<const float*>(static_cast<unsigned char*>(object) +
                                           0x40));
        if (distance < NFS_OBJ(rdata_008969BC, .field_00)) {
            best = object;
        }
    }
    return best;
}

// 0x004B0950. Whether the object stands closer to the point than the limit. A
// null object answers false with al alone; the unordered case answers false as
// well, which is the branch the original's jp takes.
bool Within_4b0950(void* object, const float* point, float limit) {
    if (object == nullptr) {
        return false;
    }
    const float distance = ::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(
        point, reinterpret_cast<const float*>(
                   static_cast<unsigned char*>(object) + 0x40));
    return distance < limit;
}

// ----------------------------------------------------------- the last pair --

// 0x004B0AB0. Pick up the word at +0x70 of the record behind 0x0091CF90 and
// answer whether it has moved since the copy at +0x18.
//
// With the switch at 0x008F86F8 down the three globals are cleared instead and
// the answer is false; that path is the reason the clearing is not folded into
// the other. Both false paths write al alone.
bool NFS_THISCALL Poll_4b0ab0(void* self) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0;
        return false;
    }

    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned value = At<unsigned>(At<void*>(owner, 0x10), 0x70);
    if (value == At<unsigned>(self, 0x18)) {
        return false;
    }
    At<unsigned>(self, 0x14) = value;
    At<unsigned>(self, 0x18) = value;
    return true;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ae190, nfs::audio::Equals_4ae190);
NFS_DIAGNOSTIC_CODE(0x004ae190, nfs::audio::Equals_4ae190);
NFS_BIND_CODE(0x004ae6b0, nfs::audio::Construct_4ae6b0);
NFS_DIAGNOSTIC_CODE(0x004ae6b0, nfs::audio::Construct_4ae6b0);
NFS_BIND_CODE(0x004ae810, nfs::audio::PauseReasonName_4ae810);
NFS_DIAGNOSTIC_CODE(0x004ae810, nfs::audio::PauseReasonName_4ae810);
NFS_BIND_CODE(0x004ae8d0, nfs::audio::g_AdjustVolPause);
NFS_DIAGNOSTIC_CODE(0x004ae8d0, nfs::audio::g_AdjustVolPause);
NFS_BIND_CODE(0x004ae990, nfs::audio::Take4c_4ae990);
NFS_DIAGNOSTIC_CODE(0x004ae990, nfs::audio::Take4c_4ae990);
NFS_BIND_CODE(0x004aea70, nfs::audio::EAXSound_GetStateRefCount);
NFS_DIAGNOSTIC_CODE(0x004aea70, nfs::audio::EAXSound_GetStateRefCount);
NFS_BIND_CODE(0x004aeaa0, nfs::audio::Lookup_4aeaa0);
NFS_DIAGNOSTIC_CODE(0x004aeaa0, nfs::audio::Lookup_4aeaa0);
NFS_BIND_CODE(0x004aebd0, nfs::audio::Scaled_4aebd0);
NFS_DIAGNOSTIC_CODE(0x004aebd0, nfs::audio::Scaled_4aebd0);
NFS_BIND_CODE(0x004aecb0, nfs::audio::Bind_4aecb0);
NFS_DIAGNOSTIC_CODE(0x004aecb0, nfs::audio::Bind_4aecb0);
NFS_BIND_CODE(0x004af050, nfs::audio::EAXSound_GetPlayerTunerCar);
NFS_DIAGNOSTIC_CODE(0x004af050, nfs::audio::EAXSound_GetPlayerTunerCar);
NFS_BIND_CODE(0x004af070, nfs::audio::Lookup_4af070);
NFS_DIAGNOSTIC_CODE(0x004af070, nfs::audio::Lookup_4af070);
NFS_BIND_CODE(0x004af380, nfs::audio::Allocate_4af380);
NFS_DIAGNOSTIC_CODE(0x004af380, nfs::audio::Allocate_4af380);
NFS_BIND_CODE(0x004af440, nfs::audio::Flush_4af440);
NFS_DIAGNOSTIC_CODE(0x004af440, nfs::audio::Flush_4af440);
NFS_BIND_CODE(0x004af4f0, nfs::audio::LayerName_4af4f0);
NFS_DIAGNOSTIC_CODE(0x004af4f0, nfs::audio::LayerName_4af4f0);
NFS_BIND_CODE(0x004afa20, nfs::audio::Handle_4afa20);
NFS_DIAGNOSTIC_CODE(0x004afa20, nfs::audio::Handle_4afa20);
NFS_BIND_CODE(0x004afa50, nfs::audio::Detach_4afa50);
NFS_DIAGNOSTIC_CODE(0x004afa50, nfs::audio::Detach_4afa50);
NFS_BIND_CODE(0x004afb20, nfs::audio::Store34_4afb20);
NFS_DIAGNOSTIC_CODE(0x004afb20, nfs::audio::Store34_4afb20);
NFS_BIND_CODE(0x004afb40, nfs::audio::Reset_4afb40);
NFS_DIAGNOSTIC_CODE(0x004afb40, nfs::audio::Reset_4afb40);
NFS_BIND_CODE(0x004afe40, nfs::audio::LoadName_4afe40);
NFS_DIAGNOSTIC_CODE(0x004afe40, nfs::audio::LoadName_4afe40);
NFS_BIND_CODE(0x004afed0, nfs::audio::Sound_GetCollisionDescription);
NFS_DIAGNOSTIC_CODE(0x004afed0, nfs::audio::Sound_GetCollisionDescription);
NFS_BIND_CODE(0x004affc0, nfs::audio::Scale_4affc0);
NFS_DIAGNOSTIC_CODE(0x004affc0, nfs::audio::Scale_4affc0);
NFS_BIND_CODE(0x004b0430, nfs::audio::Construct_4b0430);
NFS_DIAGNOSTIC_CODE(0x004b0430, nfs::audio::Construct_4b0430);
NFS_BIND_CODE(0x004b0460, nfs::audio::Construct_4b0460);
NFS_DIAGNOSTIC_CODE(0x004b0460, nfs::audio::Construct_4b0460);
NFS_BIND_CODE(0x004b0870, nfs::audio::FindWithin_4b0870);
NFS_DIAGNOSTIC_CODE(0x004b0870, nfs::audio::FindWithin_4b0870);
NFS_BIND_CODE(0x004b0950, nfs::audio::Within_4b0950);
NFS_DIAGNOSTIC_CODE(0x004b0950, nfs::audio::Within_4b0950);
NFS_BIND_CODE(0x004b0ab0, nfs::audio::Poll_4b0ab0);
NFS_DIAGNOSTIC_CODE(0x004b0ab0, nfs::audio::Poll_4b0ab0);

// Not taken from this run, and why:
//
//   0x004AE660  SEH: the body opens an fs:0 frame around 0x007C8F50, and stack
//               unwinding is switched off in the module.
//   0x004B09D0 has a mapped normal-path destructor in EAXSND8Wrapper;
//               its original native SEH boundary remains unproven.
