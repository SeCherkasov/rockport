#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/database/frontend_database_storage.h"
#include "game/hash/crc32.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/heap/general_heap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL InitBlocks_57fad0(void* self);
}
namespace nfs::sweep08 {
void NFS_THISCALL Construct_57fe80(void* self);
}
namespace nfs::file {
int Exists(const char* path);
}

namespace nfs::frontend {
namespace {
unsigned CurrentDatabaseAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_0091CF90);
#else
    return NFS_ADDR(frontendDatabaseStorage.current);
#endif
}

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

// Physical return transport for the void heap-release provider. Its own
// frame makes the one-word outgoing packet visible to native unwinding.
__attribute__((naked, noipa)) unsigned ReleaseChecksumCopy(
    [[maybe_unused]] void* copy, [[maybe_unused]] unsigned checksum) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset ebp,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register ebp\n\t"
        "mov eax,DWORD PTR [ebp+12]\n\t"
        "push DWORD PTR [ebp+8]\n\t"
        "call " NFS_ASM_CODE(4609520) "\n\t"
        "add esp,4\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa esp,4\n\t"
        ".cfi_restore ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix");
}
}  // namespace

struct cFrontendDatabase::Construction {
    cFrontendDatabase* owner = nullptr;
    void* block = nullptr;
    volatile bool credited = false;
    unsigned reply = 0;
};

void cFrontendDatabase::ReleaseUnconstructed(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}

void cFrontendDatabase::AllocateAndBegin(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.block = memory::runtime::Allocate(sizeof(cFrontendDatabase));
    state.credited = true;
    cFrontendDatabase* made = nullptr;
    if (state.block != nullptr) {
        made = Construct(static_cast<cFrontendDatabase*>(state.block));
    }
    // Native5ABB0F disarms state0 before publication and session init, even
    // when allocation failed. Do not insert a null guard on this path.
    state.credited = false;
    Global<cFrontendDatabase*>(CurrentDatabaseAddress()) = made;
    state.reply = BeginSession(made);
}

cFrontendDatabase* cFrontendDatabase::Current() {
    return Global<cFrontendDatabase* volatile>(CurrentDatabaseAddress());
}

unsigned cFrontendDatabase::Create() {
    Construction state;
    // EH map8D5F08: state0 -> -1, action873DB0 releases the allocation.
    platform::RunWithRuntimeCleanup(AllocateAndBegin, ReleaseUnconstructed, &state);
    return state.reply;
}

void cFrontendDatabase::InitializeRaceSettings() {
    for (auto& record : raceSettings) {
        record.field_00 = 0u;
        record.field_07 = 3u;
        record.field_08 = 1u;
        record.field_09 = 1u;
        record.field_0a = 1u;
        record.field_0b = 1u;
        record.field_0c = 0u;
        record.field_05 = 0u;
        record.field_04 = 2u;
        record.field_06 = 0u;
        record.field_10 = 0u;
        record.field_14 = 0u;
        record.field_0d = 3u;
    }
}

void NFS_THISCALL cFrontendDatabase::BuildRideForPlayerContext(
    cFrontendDatabase* self, int index, void* out) {
    unsigned char* car = nullptr;
    if (index >= 0 && index < 2) {
        car = static_cast<unsigned char*>(
                  At<void*>(self, 0x10 + index * 4)) + 0x414;
    }
    void* const settings = Global<cFrontendDatabase*>(CurrentDatabaseAddress());
    const unsigned flags = At<unsigned>(settings, 0x12c);
    if (((flags >> 2) & 1) == 0 && ((flags >> 6) & 1) == 0 &&
        ((flags >> 3) & 1) == 0) {
        FEPlayerCarDB::BuildRideForPlayer(
            reinterpret_cast<FEPlayerCarDB*>(car),
            At<unsigned>(At<void*>(settings, 0x10), 0xa8),
            static_cast<unsigned>(index), out);
        return;
    }
    const unsigned row = At<unsigned>(self, 0x18);
    FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<FEPlayerCarDB*>(car),
        At<unsigned>(self, ((row * 6) + index) * 4 + 0x2c),
        static_cast<unsigned>(index), out);
}

void cFrontendDatabase::InitializeDatabaseState() {
    At<unsigned>(this, 0x124) = 0u;
    At<unsigned>(this, 0x128) = 0u;
    ::nfs::sweep08::Construct_57fe80(Bytes(this, 0x134));

    At<unsigned char>(this, 0x234) = 0u;
    At<unsigned char>(this, 0x245) = 0u;
    At<unsigned char>(this, 0x267) = 0u;
    At<unsigned char>(this, 0x256) = 0u;
    At<unsigned char>(this, 0x29a) = 0u;
    At<unsigned char>(this, 0x300) = 1u;
    At<unsigned char>(this, 0x301) = 1u;
    At<unsigned char>(this, 0x310) = 0u;
    At<unsigned>(this, 0x30c) = 0x7d3u;
    At<unsigned>(this, 0x314) = 0u;
    At<unsigned>(this, 0x304) = 1u;
    At<unsigned>(this, 0x308) = 1u;
    At<unsigned>(this, 0x318) = 0xae83b9dbu;
    At<unsigned>(this, 0x31c) = 0x6a97b51fu;
    At<unsigned>(this, 0x320) = 0u;
    At<unsigned>(this, 0x324) = 0x40u;
    At<unsigned>(this, 0x328) = 0u;
    At<unsigned char>(this, 0x32c) = 0u;

    At<unsigned>(this, 0x46c) = 0u;
    ::nfs::frontend::InitBlocks_57fad0(Bytes(this, 0x570));

    // +0x10 is zeroed here as a word and written below as a pointer: two
    // access types over one address, which strict aliasing lets GCC reorder at
    // -O3, leaving the zero on top. StoreWord copies the same bytes.
    ::nfs::StoreWord(this, 0x10, 0u);
    // +14 is the second profile pointer used by5ACDD0; preserve the
    // native zero word without a conflicting unsigned lvalue.
    ::nfs::StoreWord(this, 0x14, 0u);

}

void cFrontendDatabase::ConstructProfile(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.block = memory::runtime::Allocate(sizeof(attrib::UserProfile));
    state.credited = true;
    auto* const block = static_cast<attrib::UserProfile*>(state.block);
    auto* const kept = block != nullptr ? attrib::UserProfile::Construct(block) : nullptr;

    // Native5994C8 disarms its sole allocation credit before publishing +10.
    state.credited = false;
    state.owner->userProfile = kept;
}

cFrontendDatabase* NFS_THISCALL cFrontendDatabase::Construct(cFrontendDatabase* self) {
    self->initialCarChecksum = 0u;
    self->InitializeRaceSettings();
    self->InitializeDatabaseState();
    Construction state;
    state.owner = self;
    // EH map8D4E90: state0 -> -1, action872DA0 releases only the profile
    // allocation. The vector provider owns its partial-array unwinding.
    platform::RunWithRuntimeCleanup(ConstructProfile, ReleaseUnconstructed, &state);
    Global<unsigned char>(NFS_AT(data_008F8718)) =
        ::nfs::file::Exists(reinterpret_cast<const char*>(NFS_AT(rdata_008A1DA8))) != 0
            ? 1u : 0u;
    return self;
}

unsigned cFrontendDatabase::InitializeSessionProfile() {
    field_00 = 1u;
    field_01 = 1u;
    field_03 = 0u;
    field_04 = 0u;
    attrib::UserProfile::Default(userProfile, 0, 1);
    At<unsigned>(this, 0x464) = 0u;
    At<unsigned>(this, 0x468) = 0u;
    sessionMode = 0u;
    if (NFS_OBJ(bss_00926064) != 0u && NFS_OBJ(bss_0092607C) != 0u) {
        sessionMode = 4u;
        field_00 = 2u;
    }
    field_0c = 0u;
    field_0d = 0xffu;
    field_18 = 1u;
    const unsigned car = FEPlayerCarDB::DefaultCarKey();
    DefaultRaceSettings(this);
    auto* const profile = userProfile;
    profile->SetDefaultCar(car);
    return reinterpret_cast<unsigned>(profile);
}

unsigned cFrontendDatabase::SnapshotInitialCarChecksum() {
    // Native5AB97C holds the source before HeapAlloc; callbacks cannot
    // replace the source pointer subsequently copied by REP MOVSD.
    void* const source = &userProfile->carDatabase;
    void* const copy = memory::GeneralHeap::Allocate(0x8cc8u, 0x40u);
    CopyWords(copy, source, 0x2332u);
    unsigned reply = hash::Crc32::Calculate(copy, 0x8cc8, 0xffffffffu);
    initialCarChecksum = reply;
    // HeapFree is a void provider. Preserve its physical EAX reply and the
    // checksum seed used by native5AB9AE without inventing a Named signature.
    return ReleaseChecksumCopy(copy, reply);
}

unsigned NFS_THISCALL cFrontendDatabase::BeginSession(cFrontendDatabase* self) {
    const unsigned profile = self->InitializeSessionProfile();
    if (self->initialCarChecksum != 0u) {
        return profile;
    }
    return self->SnapshotInitialCarChecksum();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005abad0, nfs::frontend::cFrontendDatabase::Create);
NFS_DIAGNOSTIC_CODE(0x005abad0, nfs::frontend::cFrontendDatabase::Create);
NFS_BIND_CODE(0x005992e0, nfs::frontend::cFrontendDatabase::Construct);
NFS_DIAGNOSTIC_CODE(0x005992e0, nfs::frontend::cFrontendDatabase::Construct);
NFS_BIND_CODE(0x005ab900, nfs::frontend::cFrontendDatabase::BeginSession);
NFS_DIAGNOSTIC_CODE(0x005ab900, nfs::frontend::cFrontendDatabase::BeginSession);
NFS_BIND_CODE(0x005996b0, nfs::frontend::cFrontendDatabase::BuildRideForPlayerContext);
NFS_DIAGNOSTIC_CODE(0x005996b0, nfs::frontend::cFrontendDatabase::BuildRideForPlayerContext);

namespace nfs::frontend {

__attribute__((naked, noipa)) void NFS_STDCALL
cFrontendDatabase::SetPlayersJoystickPort(unsigned, unsigned) {
    asm volatile("ret $8");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056dba0, nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort);
NFS_DIAGNOSTIC_CODE(0x0056dba0, nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort);
