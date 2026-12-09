#include "game/time/published_clock_ticks.h"
#include "game/audio/legacy/soundai.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Slots 0x1A0, 0x1AC and 0x28 of the member's table: thiscall, no stack
// argument. The first two answer a byte, the third a word.
using AskFn = unsigned char NFS_THISCALL(void* self);
using IdentityFn = unsigned NFS_THISCALL(void* self);

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

inline unsigned char Ask(void* member, unsigned slot) {
    return reinterpret_cast<AskFn*>(VtableOf(member)[slot / 4])(member);
}

inline unsigned Identity(void* member) {
    return reinterpret_cast<IdentityFn*>(VtableOf(member)[0x28 / 4])(member);
}

// 0x00713750, ours (stl/vectorinsert.cpp, PushBack<Push_713750>). Thiscall,
// one stack argument, `ret 0x4`.
using PushBackFn = void NFS_THISCALL(void* vector, const void* value);
// 0x007C4840 -- memmove of the C runtime, cdecl with three arguments.

// The size in elements, with the null guard the original spells out.
inline unsigned Count(void* const* first, void* const* last) {
    return first != nullptr ? static_cast<unsigned>(last - first) : 0u;
}

void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x00715820: void thiscall0, RET0. Keep formation membership in step
// with each pursuer's two current answers, then publish the formation.
void NFS_THISCALL SoundAI::SynchronizeFormations(SoundAI* self) {
    unsigned char* cursor = At<unsigned char*>(self, 0x5cu);
    while (cursor != At<unsigned char*>(self, 0x60u)) {
        void* const member = At<void*>(cursor, 0x4u);
        if (Ask(member, 0x1acu) != 0 && Ask(member, 0x1a0u) == 0) {
            self->IncludeFormationMember(member);
        } else {
            self->ExcludeFormationMember(member);
        }
        cursor += 8;
    }
    self->PublishFormationStatus();
}

void SoundAI::IncludeFormationMember(void* member) {
    // 0x00715867..0x007158E1. In, unless it is in already. The walk
    // runs to the end even once it has found its answer.
    bool present = false;
    for (void** walk = At<void**>(this, 0xecu);
         walk != At<void**>(this, 0xf0u); ++walk) {
        if (*walk != nullptr) {
            const unsigned mine = Identity(member);
            if (Identity(*walk) == mine) {
                present = true;
            }
        }
    }
    if (!present && Ask(member, 0x1a0u) == 0) {
        void* const value = member;
        ::nfs::CodeAt<PushBackFn>(0x00713750u)(Bytes(this, 0xe8u),
                                               &value);
    }
}

void SoundAI::ExcludeFormationMember(void* member) {
    // 0x007158E3..0x00715954. Out, if it is in.
    void** const first = At<void**>(this, 0xecu);
    if (first != nullptr &&
        Count(first, At<void**>(this, 0xf0u)) != 0) {
        for (void** walk = first; walk != At<void**>(this, 0xf0u);
             ++walk) {
            if (*walk == nullptr) {
                continue;
            }
            const unsigned theirs = Identity(*walk);
            if (theirs != Identity(member)) {
                continue;
            }
            void** const last = At<void**>(this, 0xf0u);
            ::nfs::memory::Copy(
                walk, walk + 1,
                static_cast<unsigned>(last - (walk + 1)) * 4u);
            At<void**>(this, 0xf0u) = At<void**>(this, 0xf0u) - 1;
            break;
        }
    }
}

void SoundAI::PublishFormationStatus() {
    // 0x00715973..0x00715991. A formation of exactly one publishes it.
    {
        void** const first = At<void**>(this, 0xecu);
        if (first != nullptr &&
            Count(first, At<void**>(this, 0xf0u)) == 1u) {
            At<void*>(this, 0xfcu) = *first;
        }
    }

    // 0x00715997..0x007159B6. A formation of any size at all is stamped.
    {
        void** const first = At<void**>(this, 0xecu);
        if (first != nullptr && Count(first, At<void**>(this, 0xf0u)) != 0) {
            field_210 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00715820, nfs::audio::SoundAI::SynchronizeFormations);
NFS_DIAGNOSTIC_CODE(0x00715820, nfs::audio::SoundAI::SynchronizeFormations);
