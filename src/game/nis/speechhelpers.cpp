#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Bodies of zSpeech.obj that have no file of their own yet.

namespace nfs::nis {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The interface keyed `key` on the object the keyed table at 0x0092FEB4
// (count at 0x0092FEBC; 0x005D51F0) holds for `name` -- _IList::Find,
// 0x005D59F0, on the object's +0x04 -- or null anywhere along the way.
void* FindInterface(unsigned name, unsigned key) {
    using SearchFn = void*(const void* first, const void* last,
                           unsigned key);
    unsigned char* const first =
        *reinterpret_cast<unsigned char**>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    void* const node = ::nfs::Named<SearchFn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + *reinterpret_cast<unsigned*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8u, name);
    if (node == nullptr) {
        return nullptr;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return nullptr;
    }
    using FindFn = void* NFS_THISCALL(void* list, unsigned key);
    return ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4), key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00707860, 152 bytes. thiscall, bare `ret`. The object our slot +0x28
// names is asked for the interface keyed 0x00404060 and that interface's
// slot +0x34 is run; the original compares its answer with 0x00890DBC and
// goes on to the same place whatever the outcome, so only the calls
// remain. The answer is 8 when our slot +0x5C answers below 0x0089096C
// (`test ah,0x5` with `jnp`); otherwise 1 when the sound AI's +0x204
// holds an object whose byte +0x58 is set, and 4 when not.
unsigned NFS_THISCALL Priority_707860(void* self) {
    using AnswerFn = unsigned NFS_THISCALL(void* self);
    using ValueFn = long double NFS_THISCALL(void* self);
    const unsigned name =
        At<AnswerFn*>(*static_cast<void**>(self), 0x28)(self);
    if (name != 0u) {
        void* const found = FindInterface(name, CodeAddress(0x00404060u));
        if (found != nullptr) {
            At<ValueFn*>(*static_cast<void**>(found), 0x34)(found);
        }
    }
    unsigned answer = 4u;
    void* const ai = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai != nullptr) {
        void* const held = At<void*>(ai, 0x204);
        if (held != nullptr && At<unsigned char>(held, 0x58) != 0) {
            answer = 1u;
        }
    }
    if (At<ValueFn*>(*static_cast<void**>(self), 0x5c)(self) <
        *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface))) {
        return 8u;
    }
    return answer;
}

}  // namespace nfs::nis

namespace nfs::nis {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PushFn = void NFS_THISCALL(void* self, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00715B90, 346 bytes. thiscall, bare `ret`; state 1 of 0x0071E3F0 asks
// it. The pursuers (+0x5C, eight-byte entries) whose slot +0x1D0 answers
// above zero are gathered into a local word vector (vtable 0x008B2658,
// 0x00712180, 0x00713750). None answers 0x00898864. Otherwise the least of
// their slots +0x1DC is the answer: the first one's, stored as a float,
// then each one below it (mask 0x05, `jp`) asked again and stored. The
// storage goes back to the pool at 0x00925B30 by hand, as the original's
// inlined destructor does.
float NFS_THISCALL Least_715b90(void* self) {
    using CountFn = int NFS_THISCALL(void* self);
    using ValueFn = long double NFS_THISCALL(void* self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    // +0x00 the vtable, +0x08 first, +0x0C last, +0x10 end; the helpers
    // take the body at +0x04, which the original leaves unwritten.
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, __builtin_offsetof(::nfs::copy::Rdata_008B264C, field_0C)), 0u, 0u, 0u, 0u};
    void* const body = &gathered[1];
    const unsigned first = At<unsigned>(base, 0x5c);
    unsigned count = 0u;
    if (first != 0u) {
        count = static_cast<unsigned>(
            static_cast<int>(At<unsigned>(base, 0x60) - first) >> 3);
    }
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(body, count);
    for (unsigned char* entry = At<unsigned char*>(base, 0x5c);
         entry != At<unsigned char*>(base, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<CountFn>(pursuer, 0x1d0)(pursuer) > 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
    void** const words = reinterpret_cast<void**>(gathered[2]);
    void** const last = reinterpret_cast<void**>(gathered[3]);
    const unsigned bytes = static_cast<unsigned>(
        (static_cast<int>(gathered[4] - gathered[2]) >> 2) << 2);
    if (words == nullptr ||
        static_cast<int>(gathered[3] - gathered[2]) >> 2 == 0) {
        if (words != nullptr) {
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, words, bytes, nullptr);
        }
        return *reinterpret_cast<const float*>(NFS_AT(sharedFloat65535));
    }
    volatile float least = static_cast<float>(
        Slot<ValueFn>(words[0], 0x1dc)(words[0]));
    for (void** cursor = words; cursor != last; ++cursor) {
        void* const pursuer = *cursor;
        if (Slot<ValueFn>(pursuer, 0x1dc)(pursuer) < least) {
            least = static_cast<float>(
                Slot<ValueFn>(pursuer, 0x1dc)(pursuer));
        }
    }
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                       words, bytes, nullptr);
    return least;
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x00707860, nfs::nis::Priority_707860);
NFS_DIAGNOSTIC_CODE(0x00707860, nfs::nis::Priority_707860);
NFS_BIND_CODE(0x00715b90, nfs::nis::Least_715b90);
NFS_DIAGNOSTIC_CODE(0x00715b90, nfs::nis::Least_715b90);
