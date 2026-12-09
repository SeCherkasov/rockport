#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/message/events/roadblock_event_name.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/object_index_storage.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/math/vectors/vector_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/class_008b24f0.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep04 {
unsigned NFS_THISCALL LookupChained_766130(void* self);
}  // namespace nfs::sweep04
namespace nfs::sweep28 {
void NFS_THISCALL UpdateTarget_707760(void* self);
}  // namespace nfs::sweep28



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00704D00, 74 bytes. thiscall, `ret 0x4`; slot 5 of 0x008B24A8, on the
// subobject at +0x38 of its owner. When the object's list (+0x04) holds
// the interface 0x004040E0 (UTL::COM::Object::_IList::Find, 0x005D59F0,
// thiscall, `ret 0x4`), it becomes a listener of the owner's +0x48 (none
// for none) under 0x00890FC0 (Sim::Collision::AddListener, 0x006FBEA0,
// cdecl).
void NFS_THISCALL Attach_704d00(void* self, void* object) {
    using FindFn = void* NFS_THISCALL(void* list, unsigned key);
    using AddFn = void(void* list, void* listener, unsigned name);
    void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x004040e0u));
    if (found == nullptr) {
        return;
    }
    const unsigned owner = reinterpret_cast<unsigned>(self) - 0x38u;
    ::nfs::CodeAt<AddFn>(0x006fbea0u)(
        reinterpret_cast<void*>(owner != 0u ? owner + 0x48u : 0u), found,
        NFS_AT(soundAIFactoryName));
}

}  // namespace nfs::audio

namespace nfs::sweep28 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

}  // namespace nfs::sweep28

namespace nfs::audio {

// ---------------------------------------------------------------------------
// 0x00706410, 51 bytes. cdecl, bare `ret`. The table `index` of the
// ninety-six-byte records at 0x0092CD18 holds its data at +0x04 and its
// count at +0x0C; 0x00703780 (cdecl) searches that range for `key`, and
// the answer is the word it finds, or null at the end.
void* FindInTable_706410(unsigned index, unsigned key) {
    unsigned char* const table =
        ::nfs::OpaqueAt(::nfs::sim::ObjectIndexStorage::Address()) + index * 0x60u;
    void** const first = At<void**>(table, 0x4);
    void** const last = first + At<unsigned>(table, 0xc);
    using SearchFn = void** (void** first, void** last, unsigned key);
    void** const found =
        ::nfs::CodeAt<SearchFn>(0x00703780u)(first, last, key);
    return found == last ? nullptr : *found;
}

}  // namespace nfs::audio

namespace nfs::sweep03 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x007075c0: linear search of a pointer array [this+8,this+0xc) by field+0x14.
int NFS_THISCALL FindByField14(void* self, int key) {
    // `this` is the sub-object at +0x74 of Class_008B24F0: its only caller,
    // 0x0071DFF0 (a slot of the 0x008B24F0 table), passes `lea ecx,[esi+0x74]`.
    // Its +0xC is the owner's +0x80, read under two pointer types, so it
    // stays At<>.
    auto* const obj = reinterpret_cast<nfs::audio::Class_008B24F0*>(
        static_cast<unsigned char*>(self) - 0x74);
    void** begin = obj->field_7c;
    void** end = At<void**>(self, 0xC);
    for (void** it = begin; it != end; ++it) {
        if (At<int>(*it, 0x14) == key) {
            // `mov eax,[eax]` at 0x007075E4 -- eax is still the iterator
            // there, so the answer is the element itself, not its first word.
            return static_cast<int>(reinterpret_cast<unsigned>(*it));
        }
    }
    return 0;
}

}  // namespace nfs::sweep03

namespace nfs::audio {

namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using ByteFn = unsigned char NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00707BF0, 701 bytes. thiscall, bare `ret`; slot 151 of 0x008B1D98.
// 0x00707760 runs first. With nothing named by our slot +0x28 the fields
// go back to rest: +0x28 to +0x36 and +0x3C, +0x3D cleared, +0x1C the
// triple at 0x008A2FB4, +0x40 1.0 and +0x44 the tick.
//
// Otherwise the object the name gives (keyed table at 0x0092FEB4) is asked
// for five interfaces: 0x004040E0 (the position), 0x00405000 (the level),
// 0x004038E0 (the sound), 0x00404040 (the count) and 0x00403700 (the
// kind). +0x4C takes the tick when +0x36 is set, whatever the object.
// With the sound interface and +0x35 set, its slots +0x34, +0x3C and +0x44
// go to our slots +0x1A8, +0x1B0 and +0x1B8; without it the three get 0,
// 0 and the triple at 0x008A2FB4, and with no object at all our slot
// +0x64 gets 0 before them. With the count interface and +0x35 set, +0x40
// takes its slot +0x4C over its slot +0x08 (unsigned, and 0x0089096C when
// the divisor is zero), and +0x44 the tick when that is above 0x008910F0
// -- compared at full width, before the store rounds it; otherwise +0x44
// the tick and +0x40 1.0. The level interface's slots +0x18 and +0x14 go
// to +0x34 and +0x30. +0x64 takes the kind of the kind interface's slot
// +0x48 (0x00766130) when that is not 0x6B, with +0x35 set; without the
// interface or the flag, 0x6B. Last, with +0x35 and +0x36 set and the
// sound AI there, +0x5C takes the tick when the distance (0x004100A0) from
// the position interface's slot +0x0C to the AI's +0x10C is not above
// +0x2C -- `test ah,0x41` with `jp`, so an unordered distance is not.
void NFS_THISCALL Update_707bf0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    using PlainFn = void NFS_THISCALL(void* self);
    using AnswerFn = unsigned NFS_THISCALL(void* self);
    using TakeFn = void NFS_THISCALL(void* self, unsigned value);
    using ValueFn = long double NFS_THISCALL(void* self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    ::nfs::Named<PlainFn>(&::nfs::sweep28::UpdateTarget_707760)(self);
    const unsigned* const tick = reinterpret_cast<const unsigned*>(
        NFS_AT(publishedWorldClockTicks));
    if (Slot<AnswerFn>(self, 0x28)(self) == 0u) {
        At<unsigned char>(base, 0x3c) = 0;
        At<unsigned char>(base, 0x3d) = 0;
        At<unsigned>(base, 0x40) = 0x3f800000u;  // 1.0f
        At<unsigned>(base, 0x44) = *tick;
        At<unsigned char>(base, 0x35) = 0;
        At<unsigned char>(base, 0x34) = 0;
        At<unsigned>(base, 0x30) = 0u;
        At<unsigned>(base, 0x2c) = 0u;
        At<unsigned>(base, 0x1c) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        At<unsigned>(base, 0x20) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        At<unsigned>(base, 0x28) = 0u;
        At<unsigned char>(base, 0x36) = 0;
        At<unsigned>(base, 0x24) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        return;
    }
    const unsigned name = Slot<AnswerFn>(self, 0x28)(self);
    void* object = nullptr;
    if (name != 0u) {
        using SearchFn = void*(const void* first, const void* last,
                               unsigned key);
        unsigned char* const first =
            *reinterpret_cast<unsigned char**>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const node = ::nfs::Named<SearchFn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + *reinterpret_cast<unsigned*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u,
            name);
        if (node != nullptr) {
            object = At<void*>(node, 0x4);
        }
    }
    void* position = nullptr;
    void* level = nullptr;
    void* count = nullptr;
    void* kind = nullptr;
    if (cop->field_36 != 0) {
        cop->field_4c = *tick;
    }
    bool sounded = false;
    if (object == nullptr) {
        Slot<TakeFn>(self, 0x64)(self, 0u);
    } else {
        using FindFn = void* NFS_THISCALL(void* list, unsigned key);
        position = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x004040e0u));
        level = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x00405000u));
        void* const sound = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x004038e0u));
        count = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x00404040u));
        kind = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x00403700u));
        if (sound != nullptr && At<unsigned char>(base, 0x35) != 0) {
            // The original reads our table before each of the sound's
            // slots runs.
            TakeFn* take = Slot<TakeFn>(self, 0x1a8);
            take(self, Slot<AnswerFn>(sound, 0x34)(sound));
            take = Slot<TakeFn>(self, 0x1b0);
            take(self, Slot<AnswerFn>(sound, 0x3c)(sound));
            take = Slot<TakeFn>(self, 0x1b8);
            take(self, Slot<AnswerFn>(sound, 0x44)(sound));
            sounded = true;
        }
    }
    if (!sounded) {
        Slot<TakeFn>(self, 0x1a8)(self, 0u);
        Slot<TakeFn>(self, 0x1b0)(self, 0u);
        Slot<TakeFn>(self, 0x1b8)(self, math::ZeroVectorAddressWord());
    }
    if (count != nullptr && At<unsigned char>(base, 0x35) != 0) {
        long double share;
        if (Slot<AnswerFn>(count, 0x8)(count) != 0u) {
            const unsigned total = Slot<AnswerFn>(count, 0x4c)(count);
            share = static_cast<long double>(
                total / Slot<AnswerFn>(count, 0x8)(count));
        } else {
            share = *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
        }
        At<float>(base, 0x40) = static_cast<float>(share);
        if (share > *reinterpret_cast<const float*>(NFS_AT(sharedFloatQuarter))) {
            cop->field_44 = *tick;
        }
    } else {
        cop->field_44 = *tick;
        At<unsigned>(base, 0x40) = 0x3f800000u;  // 1.0f
    }
    if (level != nullptr) {
        cop->field_34 = Slot<ByteFn>(level, 0x18)(level);
        At<float>(base, 0x30) =
            static_cast<float>(Slot<ValueFn>(level, 0x14)(level));
    }
    if (kind != nullptr && At<unsigned char>(base, 0x35) != 0) {
        using ObjectFn = void* NFS_THISCALL(void* self);
        const unsigned found = ::nfs::Named<AnswerFn>(&::nfs::sweep04::LookupChained_766130)(
            Slot<ObjectFn>(kind, 0x48)(kind));
        if (found != 0x6bu) {
            cop->field_64 = found;
        }
    } else {
        cop->field_64 = 0x6bu;
    }
    if (At<unsigned char>(base, 0x35) == 0 ||
        cop->field_36 == 0 || position == nullptr) {
        return;
    }
    void* const ai = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai == nullptr) {
        return;
    }
    using PointFn = const unsigned* NFS_THISCALL(void* self);
    const unsigned* const at = Slot<PointFn>(position, 0xc)(position);
    unsigned here[3] = {at[0], at[1], at[2]};
    unsigned there[3] = {At<unsigned>(ai, 0x10c), At<unsigned>(ai, 0x110),
                         At<unsigned>(ai, 0x114)};
    using DistanceFn = long double(const unsigned* a, const unsigned* b);
    if (::nfs::CodeAt<DistanceFn>(0x004100a0u)(here, there) <=
        At<float>(base, 0x2c)) {
        cop->field_5c = *tick;
    }
}
namespace {

// 0x005CC240, stringhash32: cdecl.
using HashFn = unsigned(const char* text);

// 0x00706140, 0x007061D0 and 0x00706450: cdecl, the key by value.
using RegisterFn = void*(void* self, void* handler, unsigned name,
                         unsigned flags);

// The hash of the game's own literal at `text`, registered with `handler`
// through the registrar at `registrar`.
void* Register(unsigned registrar, void* self, unsigned handler,
               unsigned text) {
    const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(text));
    return ::nfs::CodeAt<RegisterFn>(registrar)(
        self, reinterpret_cast<void*>(handler), name, 0u);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708180, 232 bytes. thiscall, bare `ret`, the answer is `self`. The
// table is 0x008B1F28; +0x08 is -1, +0x20 is 32767.0 and every other word
// from +0x04 to +0x30 is cleared. +0x34, +0x38 and +0x3C keep what
// 0x00706450 answers for the handlers 0x007049D0, 0x00700B90 and
// 0x00700BC0 under the names at 0x008B21A8, 0x00892B90 and 0x00892E94.
// +0x04 is cleared again after the third registration, before its answer
// is kept, as the original does.
void* NFS_THISCALL Construct_708180(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0xffffffffu;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008B1D98, 0x190);
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0x46fffe00u;  // 32767.0f
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    At<void*>(self, 0x34) =
        Register(CodeAddress(0x00706450u), self, CodeAddress(0x007049d0u),
                 NFS_AT(rdata_008B21A8));
    At<void*>(self, 0x38) =
        Register(CodeAddress(0x00706450u), self, CodeAddress(0x00700b90u),
                 reinterpret_cast<unsigned>(::nfs::message::RoadblockDodgedEventName()));
    void* const last = Register(CodeAddress(0x00706450u), self,
                                CodeAddress(0x00700bc0u),
                                NFS_AT(positionFieldToken));
    At<unsigned>(self, 0x4) = 0u;
    At<void*>(self, 0x3c) = last;
    return self;
}

}  // namespace nfs::audio

namespace nfs::sweep28 {

namespace {

void** FindIf_706b20(void** out, void** first, void** last, void* pred) {
    using Fn = void**(void**, void**, void**, void*);
    return ::nfs::CodeAt<Fn>(0x00706b20u)(out, first, last, pred);
}

void RemoveIf_706b60(void** out, void** first, void** last, void** hole,
                     void* pred) {
    using Fn = void**(void**, void**, void**, void**, void*);
    ::nfs::CodeAt<Fn>(0x00706b60u)(out, first, last, hole, pred);
}

}  // namespace

void** RemoveFirst_708e60(void** out, void** first, void** last, void* pred) {
    void* buffer;
    void** const answer =
        FindIf_706b20(reinterpret_cast<void**>(&buffer), first, last, pred);
    void** const found = *reinterpret_cast<void***>(answer);
    if (found == last) {
        *out = reinterpret_cast<void*>(found);
        return out;
    }
    RemoveIf_706b60(out, found + 1, last, found, pred);
    return out;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00704d00, nfs::audio::Attach_704d00);
NFS_DIAGNOSTIC_CODE(0x00704d00, nfs::audio::Attach_704d00);
NFS_BIND_CODE(0x00706410, nfs::audio::FindInTable_706410);
NFS_DIAGNOSTIC_CODE(0x00706410, nfs::audio::FindInTable_706410);
NFS_BIND_CODE(0x007075c0, nfs::sweep03::FindByField14);
NFS_DIAGNOSTIC_CODE(0x007075c0, nfs::sweep03::FindByField14);
NFS_BIND_CODE(0x00707bf0, nfs::audio::Update_707bf0);
NFS_DIAGNOSTIC_CODE(0x00707bf0, nfs::audio::Update_707bf0);
NFS_BIND_CODE(0x00708180, nfs::audio::Construct_708180);
NFS_DIAGNOSTIC_CODE(0x00708180, nfs::audio::Construct_708180);
NFS_BIND_CODE(0x00708e60, nfs::sweep28::RemoveFirst_708e60);
NFS_DIAGNOSTIC_CODE(0x00708e60, nfs::sweep28::RemoveFirst_708e60);
