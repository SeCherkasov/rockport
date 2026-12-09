#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/screens/postrace_pursuit_screen_name.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include <bit>
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
void* NFS_THISCALL Construct_58e210(void*, void*, void*, float, unsigned, unsigned);
}
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::message {
unsigned* MEnterSafeHouse__GetKind(unsigned*);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(storage) + offset);
}
void* Interior(void* storage, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(storage) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}

struct PostRacePursuitScreen::Lifetime {
    PostRacePursuitScreen* owner;
    void* setup;
    volatile int stage = -1;
};
struct PostRacePursuitScreen::Creation {
    volatile unsigned* setup;
    PostRacePursuitScreen* result;
    void* allocation;
    volatile int stage = -1;
};

// Native funclets pass memory, metadata and zero. The existing forward
// entry declares only its first physical word; retain all three words.
void PostRacePursuitScreen::CleanupAllocation(void*, unsigned, unsigned) {
    asm volatile("push 12(%%esp)\n\tpush 12(%%esp)\n\tpush 12(%%esp)\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret"
                 :: "i"(&::nfs::memory::runtime::Release));
}

// Some datum values are raw float bits. Calling its float-typed entry
// must not insert an x87 load before that third physical argument.
void* PostRacePursuitScreen::ConstructDatum(void*, unsigned, unsigned, unsigned,
                                           unsigned, unsigned) {
    asm volatile("push 24(%%esp)\n\tpush 24(%%esp)\n\tpush 24(%%esp)\n\t"
                 "push 24(%%esp)\n\tpush 24(%%esp)\n\tmov 24(%%esp),%%ecx\n\t"
                 "call %P0\n\tret" :: "i"(&Construct_58e210));
}

PostRacePursuitScreen* NFS_THISCALL PostRacePursuitScreen::Initialize(
    void* storage, void* setup) {
    Lifetime state{static_cast<PostRacePursuitScreen*>(storage), setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseBase, &state);
    return state.owner;
}

void PostRacePursuitScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) ::nfs::frontend::ArrayScrollerMenu::Destroy(state.owner);
}

void PostRacePursuitScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    PostRacePursuitScreen* const owner = state.owner;
    auto* const fields = static_cast<volatile PostRacePursuitScreen*>(owner);
    ArrayScrollerMenu::Initialize(owner, state.setup, 1, 9, 0);
    state.stage = 0;
    fields->base.table = NFS_AT(rdata_008A16D0, 0x60);
    fields->scroller.table = NFS_AT(rdata_008A16D0, 0x54);
    fields->page = 0;
    fields->titleHash = 0xc6be1c1fu;

    char name[0x20];
    for (unsigned index = 1; std::bit_cast<int>(index - 1u) < fields->scroller.visibleCount; ++index) {
        str::FormatIgnoringSize(name, sizeof(name), Text(NFS_AT(rdata_008A0EFC)), std::bit_cast<int>(index));
        const char* screen = fields->base.packageName;
        unsigned key = str::HashUpperUnsigned(name);
        void* const group = SelectByName(screen, reinterpret_cast<const void*>(key));

        str::FormatIgnoringSize(name, sizeof(name), Text(NFS_AT(rdata_008A2A94)), std::bit_cast<int>(index));
        screen = fields->base.packageName;
        key = str::HashUpperUnsigned(name);
        void* const first = SelectNodeOfKind2_5251e0(screen, reinterpret_cast<const void*>(key));

        str::FormatIgnoringSize(name, sizeof(name), Text(NFS_AT(rdata_008A26BC)), std::bit_cast<int>(index));
        screen = fields->base.packageName;
        key = str::HashUpperUnsigned(name);
        void* const second = SelectNodeOfKind2_5251e0(screen, reinterpret_cast<const void*>(key));

        str::FormatIgnoringSize(name, sizeof(name), Text(NFS_AT(rdata_008A2A8C)), std::bit_cast<int>(index));
        screen = fields->base.packageName;
        key = str::HashUpperUnsigned(name);
        void* const check = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(key));

        str::FormatIgnoringSize(name, sizeof(name), Text(NFS_AT(rdata_008A2A84)), std::bit_cast<int>(index));
        screen = fields->base.packageName;
        key = str::HashUpperUnsigned(name);
        void* const empty = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(key));

        void* const row = ::nfs::memory::runtime::Allocate(0x28);
        if (row != nullptr) {
            At<void*>(row, 0x18) = first;
            At<void*>(row, 0xc) = group;
            At<unsigned>(row, 0x10) = 0;
            At<unsigned>(row, 0) = NFS_AT(rdata_008A16D0, 0x4c);
            At<void*>(row, 0x14) = group;
            At<void*>(row, 0x1c) = second;
            At<void*>(row, 0x20) = check;
            At<void*>(row, 0x24) = empty;
        }
        // Failure still performs the native stores before the fault.
        void* const observedRow = Opaque(row);
        At<void*>(observedRow, 0x10) = Interior(owner, 0xc4);
        void* const link = Interior(observedRow, 4);
        void* const last = fields->scroller.rows.previous;
        At<void*>(last, 0) = link;
        fields->scroller.rows.previous = link;
        At<void*>(link, 4) = last;
        At<void*>(link, 0) = &owner->scroller.rows;
    }
    RefreshContent(owner);
    state.stage = -1;
}

void NFS_THISCALL PostRacePursuitScreen::Destroy(PostRacePursuitScreen* self) {
    Lifetime state{self, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}

void PostRacePursuitScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile PostRacePursuitScreen*>(state.owner);
    fields->base.table = NFS_AT(rdata_008A16D0, 0x60);
    fields->scroller.table = NFS_AT(rdata_008A16D0, 0x54);
    auto& pending = static_cast<volatile PursuitData&>(CurrentPursuitData()).pendingSafeHouseNotice;
    const unsigned flag = pending;
    state.stage = 0;
    if (flag != 0) {
        pending = 0;
        unsigned kind;
        message::MEnterSafeHouse__GetKind(&kind);
        volatile unsigned notice[5];
        notice[0] = kind;
        notice[1] = 0;
        notice[2] = 0x14;
        notice[3] = 0;
        notice[4] = NFS_AT(safehouseLocationToken);
        message::Post_654af0(const_cast<unsigned*>(notice), 0x20d60dbfu);
    }
    state.stage = -1;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.owner);
}

PostRacePursuitScreen* PostRacePursuitScreen::Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&PostRacePursuitScreen::CreateArguments));
}
PostRacePursuitScreen* PostRacePursuitScreen::CreateArguments(volatile unsigned* setup) {
    Creation state{setup, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
void PostRacePursuitScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    void* const storage = ::nfs::memory::runtime::Allocate(0xe8);
    state.allocation = storage;
    state.stage = 0;
    if (storage != nullptr) {
        void* const setup = reinterpret_cast<void*>(*state.setup);
        state.result = Initialize(storage, setup);
    }
    state.stage = -1;
}
void PostRacePursuitScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CleanupAllocation(state.allocation, NFS_AT(postRacePursuitScreenName), 0);
}

PostRacePursuitScreen* NFS_THISCALL PostRacePursuitScreen::Delete(
    PostRacePursuitScreen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&PostRacePursuitScreen::DeleteArguments));
}
PostRacePursuitScreen* PostRacePursuitScreen::DeleteArguments(
    PostRacePursuitScreen* self, volatile unsigned* flags) {
    Destroy(self);
    if ((*flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a9430, nfs::frontend::PostRacePursuitScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x005a9430, nfs::frontend::PostRacePursuitScreen::Initialize);
NFS_BIND_CODE(0x0058e320, nfs::frontend::PostRacePursuitScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0058e320, nfs::frontend::PostRacePursuitScreen::Destroy);
NFS_BIND_CODE(0x005a9660, nfs::frontend::PostRacePursuitScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005a9660, nfs::frontend::PostRacePursuitScreen::Create);
NFS_BIND_CODE(0x00597b70, nfs::frontend::PostRacePursuitScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00597b70, nfs::frontend::PostRacePursuitScreen::Delete);

namespace nfs::frontend {

// The deleting entry must see the original flags word at ESP+4.
__attribute__((naked, noipa)) PostRacePursuitScreen* NFS_THISCALL DeletePostRacePursuitScreenFromInterface(void*, unsigned) {
    asm volatile("subl $0x2c, %%ecx\n\tjmp %P0"
                 : : "i"(&PostRacePursuitScreen::Delete) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e3d0, nfs::frontend::DeletePostRacePursuitScreenFromInterface);
NFS_DIAGNOSTIC_CODE(0x0058e3d0, nfs::frontend::DeletePostRacePursuitScreenFromInterface);
