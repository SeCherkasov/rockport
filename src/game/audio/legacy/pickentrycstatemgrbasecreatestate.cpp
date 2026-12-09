#include "core/field.h"
#include "core/original_data/location.h"
#include "game/audio/effects/eaxaemspendingnode.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/legacy/cstatemgr_base.h"
#include "game/audio/effects/eaxaemsmanager.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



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

}  // namespace

// ---------------------------------------------------------------------------
// 0x004E5770 and 0x004E5870, 243 bytes each, thiscall with two stack words and
// `ret 0x8`. The two differ in one thing only -- the address of the list head,
// 0x009148BC against 0x0091494C -- so they are one template with the head as
// its parameter.
//
// The head is a circular list threaded through +0x00, and every link carries
// its entry at +0x08. The entry's first word packs three fields: bits 4..15
// are the slot the caller asks for, bits 16..23 a kind. An entry matches when
// its slot equals the second argument and either the kind equals the caller's
// own kind (this +0x0C), or -- for kinds 3, 5, 12 and 4 -- the kind is 2.
//
// The first match is remembered in `found` and kept: the tests that follow
// read as repeated because MSVC merged two paths through the same block, and
// both write `found` only when it is still empty.
//
// A match whose byte at +0x02 does not agree with the kind hands `found` over
// to the current entry instead; otherwise the entry's own chain off +0x08 is
// walked until it meets `found` or runs out.
//
// The answer is the found entry's +0x0C, and it is also the object the packed
// word is published into at +0x20. The original tests that word for zero and
// still writes through it: the branch proves the zero to the compiler, so the
// write needs a barrier or GCC folds the whole tail away.
template <auto Head>
void* NFS_THISCALL PickEntry(void* self, unsigned first, unsigned slot) {
    void* found = nullptr;

    for (void* link = Global<void*>(Head.Address());
         link != reinterpret_cast<void*>(Head.Address()); link = At<void*>(link, 0x0)) {
        void* const entry = At<void*>(link, 0x8);
        const int packed = At<int>(entry, 0x0);
        if (((packed >> 4) & 0xfff) != static_cast<int>(slot)) {
            continue;
        }

        const int kind = At<int>(self, 0xc);
        const bool aliased = kind == 3 || kind == 5 || kind == 0xc || kind == 4;
        int tag = (packed >> 0x10) & 0xff;
        if (!(aliased && tag == 2)) {
            tag = (packed >> 0x10) & 0xff;
            if (tag != kind) {
                continue;
            }
        }

        if (found == nullptr) {
            found = entry;
        }
        if (tag != kind) {
            continue;
        }
        if (found == nullptr) {
            found = entry;
        }

        if (At<unsigned char>(found, 0x2) != kind) {
            found = entry;
            continue;
        }

        void* walk = At<void*>(entry, 0x8);
        while (walk != nullptr && walk != found) {
            walk = At<void*>(walk, 0x8);
        }
    }

    if (found == nullptr) {
        return nullptr;
    }

    void* owner = At<void*>(found, 0xc);
    if (owner != nullptr) {
        using ReportFn = void*(unsigned);
        owner = At<ReportFn*>(found, 0xc)(At<unsigned char>(found, 0x3) & 0xfu);
    }

    unsigned packed = static_cast<unsigned>(At<int>(self, 0xc));
    packed = (packed << 5) | first;
    packed = (packed << 7) | slot;
    packed <<= 4;
    // The zero is proved by the branch above, so GCC is free to drop the
    // store together with everything that reaches it. The original writes
    // through it all the same.
    At<unsigned>(::nfs::Opaque(owner), 0x20) = packed;
    return owner;
}

// ---------------------------------------------------------------------------
// 0x004E5970, 234 bytes, thiscall with two stack words and `ret 0x8`. Eleven
// callers. The same circular list as above, at 0x009145B0, but matched on
// different fields and with a different tail: this one does not just answer
// the entry, it attaches it to the caller.
//
// The entry's first word is read twice: bits 16..23 against this +0x0C, and
// the low half-word against the first argument. A first match is kept in
// `found`, and a later entry replaces it when `found`'s own low half-word
// stops agreeing, or when walking the entry's +0x08 chain arrives back at it.
//
// The answer is the found entry's +0x0C -- called with the low nibble of its
// byte +0x03 when it is not null -- and the object that comes back is filled
// in from the caller and threaded onto the caller's list at +0x10, which is
// kept singly linked through +0x04 and counted at +0x14.
//
// The store through the answer needs a barrier for the same reason as above:
// the branch proves the null to the compiler, and the original writes anyway.
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void* self, unsigned wanted,
                                              unsigned unused) {
    auto* const stateMgr = static_cast<::nfs::audio::CSTATEMGR_Base*>(self);
    static_cast<void>(unused);

    void* found = nullptr;
    const int kind = stateMgr->field_c;

    for (void* link = NFS_OBJ(bss_009145B0, .field_00);
         link != reinterpret_cast<void*>(NFS_AT(bss_009145B0));
         link = At<void*>(link, 0x0)) {
        void* const entry = At<void*>(link, 0x8);
        const unsigned packed = At<unsigned>(entry, 0x0);
        if (static_cast<int>((packed >> 0x10) & 0xff) != kind) {
            continue;
        }
        if (found == nullptr) {
            found = entry;
        }
        if ((packed & 0xffff) != wanted) {
            continue;
        }
        if ((At<unsigned>(found, 0x0) & 0xffff) != wanted) {
            found = entry;
            continue;
        }
        void* walk = At<void*>(entry, 0x8);
        while (walk != nullptr) {
            if (walk == found) {
                found = entry;
                break;
            }
            walk = At<void*>(walk, 0x8);
        }
    }

    if (found == nullptr) {
        return nullptr;
    }

    void* made = At<void*>(found, 0xc);
    if (made != nullptr) {
        using MakeFn = void*(int);
        made = At<MakeFn*>(found, 0xc)(
            static_cast<signed char>(At<unsigned char>(found, 0x3)) & 0xf);
    }

    void* const answer = ::nfs::Opaque(made);
    At<void*>(answer, 0xc) = self;
    At<unsigned>(answer, 0x10) = stateMgr->field_14;
    At<unsigned>(answer, 0x14) = static_cast<unsigned>(kind);
    At<unsigned>(answer, 0x18) = wanted;

    void* tail = stateMgr->field_10;
    if (tail == nullptr) {
        stateMgr->field_10 = answer;
        stateMgr->field_14 = stateMgr->field_14 + 1u;
        return answer;
    }
    while (At<void*>(tail, 0x4) != nullptr) {
        tail = At<void*>(tail, 0x4);
    }
    At<void*>(answer, 0x8) = tail;
    At<void*>(tail, 0x4) = answer;
    stateMgr->field_14 = stateMgr->field_14 + 1u;
    return answer;
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x004e5770, nfs::audio::PickEntry<NFS_COPY_LOCATION(bss_009148BC)>);
NFS_DIAGNOSTIC_CODE(0x004e5770, nfs::audio::PickEntry<NFS_COPY_LOCATION(bss_009148BC)>);
NFS_BIND_CODE(0x004e5870, nfs::audio::PickEntry<NFS_COPY_LOCATION(bss_0091494C)>);
NFS_DIAGNOSTIC_CODE(0x004e5870, nfs::audio::PickEntry<NFS_COPY_LOCATION(bss_0091494C)>);
NFS_BIND_CODE(0x004e5970, nfs::audio::CSTATEMGR_Base_CreateState);
NFS_DIAGNOSTIC_CODE(0x004e5970, nfs::audio::CSTATEMGR_Base_CreateState);
