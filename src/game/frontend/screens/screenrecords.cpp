#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/unlock_records.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);
void* Lookup_577640(const char* name);
}  // namespace nfs::frontend
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str


// Remaining tracker tables, published name buffers, and part-slot flags.
//
//   0x00572480  wipe the tracker's tables and, if asked, free it
//   0x0057E5B0  put the two names in place and hand the screen the new one
//   0x00577680  read a part out of an attribute record and flag its slot
//
// The CRT's free is reached at 0x007C7250 rather than through the five-byte
// relay at 0x00652B00: the relay has been ours since `msvc/relay.cpp`, and
// going through it would put our own jump in front of our own code.

namespace nfs::frontend {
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

// 0x00572480 -- this in ecx, one word on the stack, `ret 4`, and the object
// comes back in eax the way every MSVC destructor hands itself back.
//
// Three runs of words go to zero -- 0x80 of them at 0x0091D5B0, 0x40 at
// 0x0091D7B4 and 0x40 at 0x0091D4B0 -- along with the byte at 0x0091D8C0 and
// the word at 0x0091D8C4. Bit zero of the flag word is the usual one: set, and
// the object itself is freed as well.
//
// Nothing in the image calls this directly; it is reached through a table.
void* NFS_THISCALL DestroyTracker_572480(void* self, unsigned flags) {
    TextInputTracker::ResetGlobal();

    if ((flags & 1u) != 0u) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

// 0x0057E5B0 -- cdecl, two words, bare `ret`.
//
// The first name always goes into the buffer at 0x008F3F80 and raises the byte
// at 0x0091CF68; the second is optional, and only when it is there does the
// buffer at 0x008F3FC0 get written and the byte at 0x0091CF69 go up. Both
// original copies use all 64 bytes without guaranteeing termination. Reserve
// byte 63 for NUL before publishing either fixed buffer to string consumers.
//
// Then the screen at 0x0091CADC is asked whether it already answers to the
// name at 0x008F4318, and the answer picks which of the two entry points takes
// the word at 0x008F4000. Both are thiscall on that same screen, both take
// four words, and the original tail-calls each of them, so whatever they leave
// in eax is this body's answer as well.
void PublishNames_57e5b0(const char* name, const char* second) {
    MovieRequestState::SetActive(true);
    MovieRequestState::SetHasCompletionName(false);
    MovieRequestState::CopyBounded(MovieRequestState::TutorialName(), name);

    if (second != nullptr) {
        MovieRequestState::SetHasCompletionName(true);
        MovieRequestState::CopyBounded(MovieRequestState::CompletionName(), second);
    }

    using EnterFn = void NFS_THISCALL(void*, void*, void*, void*, void*);
    if (::nfs::Named<unsigned char NFS_THISCALL(void*, const char*)>(&::nfs::frontend::NameMatches_516b90)(NFS_OBJ(publishedFrontendController),
                         Global<const char*>(NFS_AT(data_008F4318))) != 0u) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<EnterFn>(NFS_OBJ(publishedFrontendController),
                                                NFS_OBJ(data_008F4000),
                                                nullptr, nullptr, nullptr);
        return;
    }
    ::nfs::frontend::ScreenPackageStack::PushAs<EnterFn>(NFS_OBJ(publishedFrontendController),
                                            NFS_OBJ(data_008F4000),
                                            nullptr, nullptr, nullptr);
}

// 0x00577680 -- cdecl, one word, bare `ret`.
//
// Three attribute lookups on the record, each falling back to the four-byte
// default when the key is not there. The first, 0xC385F75D, is asked for and
// then thrown away -- the original does not so much as look at the pointer it
// gets back -- and only the other two are read: 0x3C2FDAAB is a name and
// 0xD267FACC a number.
//
// The name goes through the table at 0x00577640 and comes back as a slot
// number; zero means the name is not one this knows, and nothing is written.
// Slot 0x32, the decal slot, is not one slot but four, and the number picks
// which: 1, 2 and 3 name 0x2C, 0x2E and 0x30, and anything else leaves 0x32
// standing.
//
// The number is then clamped up to zero -- a negative one writes zero, not its
// low byte -- and its low byte goes to four of the eight bytes the slot owns
// in the run at 0x0091CD10: +0, +1, +4 and +5.
void FlagPartSlot_577680(void* record) {
    using GetFn = void* NFS_THISCALL(void*, unsigned, int);
    using DefaultFn = void*(unsigned);

    void* held = ::nfs::Named<GetFn>(&::nfs::attrib::GetValuePtr)(record, 0xc385f75du, 0);
    if (held == nullptr) {
        held = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    static_cast<void>(held);

    void* named = ::nfs::Named<GetFn>(&::nfs::attrib::GetValuePtr)(record, 0x3c2fdaabu, 0);
    if (named == nullptr) {
        named = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const char* const name = *reinterpret_cast<const char* const*>(named);

    void* counted = ::nfs::Named<GetFn>(&::nfs::attrib::GetValuePtr)(record, 0xd267faccu, 0);
    if (counted == nullptr) {
        counted = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const int value = *reinterpret_cast<const int*>(counted);

    unsigned slot = reinterpret_cast<unsigned>(
        ::nfs::Named<void*(const char*)>(&::nfs::frontend::Lookup_577640)(name));
    if (slot == 0u) {
        return;
    }
    if (slot == 0x32u) {
        if (value == 1) {
            slot = 0x2cu;
        } else if (value == 2) {
            slot = 0x2eu;
        } else if (value == 3) {
            slot = 0x30u;
        }
    }

    const unsigned char level =
        (value >= 0) ? static_cast<unsigned char>(value) : 0u;
    auto& flags = UnlockRows()[slot].bytes;
    flags[0] = level;
    flags[1] = level;
    flags[4] = level;
    flags[5] = level;
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00572480, nfs::frontend::DestroyTracker_572480);
NFS_DIAGNOSTIC_CODE(0x00572480, nfs::frontend::DestroyTracker_572480);
NFS_BIND_CODE(0x0057e5b0, nfs::frontend::PublishNames_57e5b0);
NFS_DIAGNOSTIC_CODE(0x0057e5b0, nfs::frontend::PublishNames_57e5b0);
NFS_BIND_CODE(0x00577680, nfs::frontend::FlagPartSlot_577680);
NFS_DIAGNOSTIC_CODE(0x00577680, nfs::frontend::FlagPartSlot_577680);
