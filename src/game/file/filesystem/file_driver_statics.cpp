#include "game/file/filesystem/file_driver.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
int FileDriver::InitializeStatic(const char* name, void (*reset)()) {
    // This derived dispatch identity is proven; its class name is not.
    return InitializeStatic(name, reinterpret_cast<void*>(NFS_AT(rdata_008C2124,
        __builtin_offsetof(::nfs::copy::Rdata_008C2124, field_0C))), reset);
}
int FileDriver::InitializeStatic(const char* name, void* dispatch, void (*reset)()) {
    ConstructWithDispatch(this, name, dispatch);
    // The native atexit boundary returns status, not the stored callback bits.
    return runtime::ExitRegistry::RegisterCallback(reset) != nullptr ? 0 : -1;
}

namespace {
constexpr unsigned kRootDriverSlot = 16;
constexpr unsigned kDriveCount = 26;

// Startup registration order is independent of the logical drive order.
constexpr char kStartupDriveLetters[kDriveCount + 1]{
    'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K',
    'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S',
    '\0', 'A', 'B', 'C', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z',
};

// A native driver consists of the dispatch word followed by its inline name.
struct StaticDriverStorage {
    FileDriver driver;
    char name[16];
};
static_assert(sizeof(StaticDriverStorage) == 0x14);
static_assert(offsetof(StaticDriverStorage, name) == 4);

constinit StaticDriverStorage gRootDriver{};
constinit StaticDriverStorage gDriveDrivers[kDriveCount]{};
constinit FileDriver* gSelectedDrivers[kDriveCount]{};


template<unsigned Slot> FileDriver* DriverStorage() {
    static_assert(Slot <= kDriveCount);
    if constexpr (Slot == kRootDriverSlot) return &gRootDriver.driver;
    else return &gDriveDrivers[kStartupDriveLetters[Slot] - 'A'].driver;
}

FileDriver** SelectedDrivers() {
    return gSelectedDrivers;
}

FileDriver* DriverByLetter(unsigned letter) {
    return &gDriveDrivers[letter].driver;
}
template<unsigned Slot> const char* DriverName() {
    static_assert(Slot <= kDriveCount);
    if constexpr (Slot == kRootDriverSlot) {
        return "null:";
    } else {
        static constexpr char name[]{kStartupDriveLetters[Slot], ':', '\0'};
        return name;
    }
}
} // namespace

FileDriver* StaticFileDrivers::Root() { return DriverStorage<kRootDriverSlot>(); }

int StaticFileDrivers::SelectLogicalDrives(unsigned mask) {
    FileDriver** const selected = SelectedDrivers();
    memory::PlatformBlockTransfers::Clear(selected, kDriveCount * sizeof(*selected));
    int count = 0;
    for (unsigned bit = 0; bit < kDriveCount; ++bit) {
        if ((mask & (1u << bit)) != 0u) selected[count++] = DriverByLetter(bit);
    }
    return count;
}

FileDriver* StaticFileDrivers::Selected(unsigned index) {
    return SelectedDrivers()[index];
}

template<unsigned Slot> void ResetStaticFileDriver() {
    DriverStorage<Slot>()->ResetDispatch();
}
template<unsigned Slot> void InitializeStaticFileDriver() {
    DriverStorage<Slot>()->InitializeStatic(DriverName<Slot>(), &ResetStaticFileDriver<Slot>);
}
template<unsigned Slot> int InitializeStaticFileDriverWithStatus() {
    return DriverStorage<Slot>()->InitializeStatic(DriverName<Slot>(), &ResetStaticFileDriver<Slot>);
}
template<> int InitializeStaticFileDriverWithStatus<16>() {
    // The sibling at 88DAD6 uses a distinct, unnamed dispatch identity.
    return DriverStorage<16>()->InitializeStatic(DriverName<16>(),
        reinterpret_cast<void*>(NFS_AT(rdata_008C1FB4)), &ResetStaticFileDriver<16>);
}
} // namespace nfs::file

NFS_BIND_CODE(0x0088db80, nfs::file::InitializeStaticFileDriver<0>);
NFS_DIAGNOSTIC_CODE(0x0088db80, nfs::file::InitializeStaticFileDriver<0>);
NFS_BIND_CODE(0x0088f170, nfs::file::ResetStaticFileDriver<0>);
NFS_DIAGNOSTIC_CODE(0x0088f170, nfs::file::ResetStaticFileDriver<0>);
NFS_BIND_CODE(0x0088dba5, nfs::file::InitializeStaticFileDriver<1>);
NFS_DIAGNOSTIC_CODE(0x0088dba5, nfs::file::InitializeStaticFileDriver<1>);
NFS_BIND_CODE(0x0088f17b, nfs::file::ResetStaticFileDriver<1>);
NFS_DIAGNOSTIC_CODE(0x0088f17b, nfs::file::ResetStaticFileDriver<1>);
NFS_BIND_CODE(0x0088dbca, nfs::file::InitializeStaticFileDriver<2>);
NFS_DIAGNOSTIC_CODE(0x0088dbca, nfs::file::InitializeStaticFileDriver<2>);
NFS_BIND_CODE(0x0088f186, nfs::file::ResetStaticFileDriver<2>);
NFS_DIAGNOSTIC_CODE(0x0088f186, nfs::file::ResetStaticFileDriver<2>);
NFS_BIND_CODE(0x0088dbef, nfs::file::InitializeStaticFileDriver<3>);
NFS_DIAGNOSTIC_CODE(0x0088dbef, nfs::file::InitializeStaticFileDriver<3>);
NFS_BIND_CODE(0x0088f191, nfs::file::ResetStaticFileDriver<3>);
NFS_DIAGNOSTIC_CODE(0x0088f191, nfs::file::ResetStaticFileDriver<3>);
NFS_BIND_CODE(0x0088dc14, nfs::file::InitializeStaticFileDriver<4>);
NFS_DIAGNOSTIC_CODE(0x0088dc14, nfs::file::InitializeStaticFileDriver<4>);
NFS_BIND_CODE(0x0088f19c, nfs::file::ResetStaticFileDriver<4>);
NFS_DIAGNOSTIC_CODE(0x0088f19c, nfs::file::ResetStaticFileDriver<4>);
NFS_BIND_CODE(0x0088dc39, nfs::file::InitializeStaticFileDriver<5>);
NFS_DIAGNOSTIC_CODE(0x0088dc39, nfs::file::InitializeStaticFileDriver<5>);
NFS_BIND_CODE(0x0088f1a7, nfs::file::ResetStaticFileDriver<5>);
NFS_DIAGNOSTIC_CODE(0x0088f1a7, nfs::file::ResetStaticFileDriver<5>);
NFS_BIND_CODE(0x0088dc5e, nfs::file::InitializeStaticFileDriver<6>);
NFS_DIAGNOSTIC_CODE(0x0088dc5e, nfs::file::InitializeStaticFileDriver<6>);
NFS_BIND_CODE(0x0088f1b2, nfs::file::ResetStaticFileDriver<6>);
NFS_DIAGNOSTIC_CODE(0x0088f1b2, nfs::file::ResetStaticFileDriver<6>);
NFS_BIND_CODE(0x0088dc83, nfs::file::InitializeStaticFileDriver<7>);
NFS_DIAGNOSTIC_CODE(0x0088dc83, nfs::file::InitializeStaticFileDriver<7>);
NFS_BIND_CODE(0x0088f1bd, nfs::file::ResetStaticFileDriver<7>);
NFS_DIAGNOSTIC_CODE(0x0088f1bd, nfs::file::ResetStaticFileDriver<7>);
NFS_BIND_CODE(0x0088dca8, nfs::file::InitializeStaticFileDriver<8>);
NFS_DIAGNOSTIC_CODE(0x0088dca8, nfs::file::InitializeStaticFileDriver<8>);
NFS_BIND_CODE(0x0088f1c8, nfs::file::ResetStaticFileDriver<8>);
NFS_DIAGNOSTIC_CODE(0x0088f1c8, nfs::file::ResetStaticFileDriver<8>);
NFS_BIND_CODE(0x0088dccd, nfs::file::InitializeStaticFileDriver<9>);
NFS_DIAGNOSTIC_CODE(0x0088dccd, nfs::file::InitializeStaticFileDriver<9>);
NFS_BIND_CODE(0x0088f1d3, nfs::file::ResetStaticFileDriver<9>);
NFS_DIAGNOSTIC_CODE(0x0088f1d3, nfs::file::ResetStaticFileDriver<9>);
NFS_BIND_CODE(0x0088dcf2, nfs::file::InitializeStaticFileDriver<10>);
NFS_DIAGNOSTIC_CODE(0x0088dcf2, nfs::file::InitializeStaticFileDriver<10>);
NFS_BIND_CODE(0x0088f1de, nfs::file::ResetStaticFileDriver<10>);
NFS_DIAGNOSTIC_CODE(0x0088f1de, nfs::file::ResetStaticFileDriver<10>);
NFS_BIND_CODE(0x0088dd17, nfs::file::InitializeStaticFileDriver<11>);
NFS_DIAGNOSTIC_CODE(0x0088dd17, nfs::file::InitializeStaticFileDriver<11>);
NFS_BIND_CODE(0x0088f1e9, nfs::file::ResetStaticFileDriver<11>);
NFS_DIAGNOSTIC_CODE(0x0088f1e9, nfs::file::ResetStaticFileDriver<11>);
NFS_BIND_CODE(0x0088dd3c, nfs::file::InitializeStaticFileDriver<12>);
NFS_DIAGNOSTIC_CODE(0x0088dd3c, nfs::file::InitializeStaticFileDriver<12>);
NFS_BIND_CODE(0x0088f1f4, nfs::file::ResetStaticFileDriver<12>);
NFS_DIAGNOSTIC_CODE(0x0088f1f4, nfs::file::ResetStaticFileDriver<12>);
NFS_BIND_CODE(0x0088dd61, nfs::file::InitializeStaticFileDriver<13>);
NFS_DIAGNOSTIC_CODE(0x0088dd61, nfs::file::InitializeStaticFileDriver<13>);
NFS_BIND_CODE(0x0088f1ff, nfs::file::ResetStaticFileDriver<13>);
NFS_DIAGNOSTIC_CODE(0x0088f1ff, nfs::file::ResetStaticFileDriver<13>);
NFS_BIND_CODE(0x0088dd86, nfs::file::InitializeStaticFileDriver<14>);
NFS_DIAGNOSTIC_CODE(0x0088dd86, nfs::file::InitializeStaticFileDriver<14>);
NFS_BIND_CODE(0x0088f20a, nfs::file::ResetStaticFileDriver<14>);
NFS_DIAGNOSTIC_CODE(0x0088f20a, nfs::file::ResetStaticFileDriver<14>);
NFS_BIND_CODE(0x0088ddab, nfs::file::InitializeStaticFileDriver<15>);
NFS_DIAGNOSTIC_CODE(0x0088ddab, nfs::file::InitializeStaticFileDriver<15>);
NFS_BIND_CODE(0x0088f215, nfs::file::ResetStaticFileDriver<15>);
NFS_DIAGNOSTIC_CODE(0x0088f215, nfs::file::ResetStaticFileDriver<15>);

NFS_BIND_CODE(0x0088dad6, nfs::file::InitializeStaticFileDriverWithStatus<16>);
NFS_DIAGNOSTIC_CODE(0x0088dad6, nfs::file::InitializeStaticFileDriverWithStatus<16>);
NFS_BIND_CODE(0x0088f13a, nfs::file::ResetStaticFileDriver<16>);
NFS_DIAGNOSTIC_CODE(0x0088f13a, nfs::file::ResetStaticFileDriver<16>);

NFS_BIND_CODE(0x0088db11, nfs::file::InitializeStaticFileDriverWithStatus<17>);
NFS_DIAGNOSTIC_CODE(0x0088db11, nfs::file::InitializeStaticFileDriverWithStatus<17>);
NFS_BIND_CODE(0x0088f14f, nfs::file::ResetStaticFileDriver<17>);
NFS_DIAGNOSTIC_CODE(0x0088f14f, nfs::file::ResetStaticFileDriver<17>);

NFS_BIND_CODE(0x0088db36, nfs::file::InitializeStaticFileDriverWithStatus<18>);
NFS_DIAGNOSTIC_CODE(0x0088db36, nfs::file::InitializeStaticFileDriverWithStatus<18>);
NFS_BIND_CODE(0x0088f15a, nfs::file::ResetStaticFileDriver<18>);
NFS_DIAGNOSTIC_CODE(0x0088f15a, nfs::file::ResetStaticFileDriver<18>);

NFS_BIND_CODE(0x0088db5b, nfs::file::InitializeStaticFileDriverWithStatus<19>);
NFS_DIAGNOSTIC_CODE(0x0088db5b, nfs::file::InitializeStaticFileDriverWithStatus<19>);
NFS_BIND_CODE(0x0088f165, nfs::file::ResetStaticFileDriver<19>);
NFS_DIAGNOSTIC_CODE(0x0088f165, nfs::file::ResetStaticFileDriver<19>);

NFS_BIND_CODE(0x0088ddd0, nfs::file::InitializeStaticFileDriverWithStatus<20>);
NFS_DIAGNOSTIC_CODE(0x0088ddd0, nfs::file::InitializeStaticFileDriverWithStatus<20>);
NFS_BIND_CODE(0x0088f220, nfs::file::ResetStaticFileDriver<20>);
NFS_DIAGNOSTIC_CODE(0x0088f220, nfs::file::ResetStaticFileDriver<20>);

NFS_BIND_CODE(0x0088ddf5, nfs::file::InitializeStaticFileDriverWithStatus<21>);
NFS_DIAGNOSTIC_CODE(0x0088ddf5, nfs::file::InitializeStaticFileDriverWithStatus<21>);
NFS_BIND_CODE(0x0088f22b, nfs::file::ResetStaticFileDriver<21>);
NFS_DIAGNOSTIC_CODE(0x0088f22b, nfs::file::ResetStaticFileDriver<21>);

NFS_BIND_CODE(0x0088de1a, nfs::file::InitializeStaticFileDriverWithStatus<22>);
NFS_DIAGNOSTIC_CODE(0x0088de1a, nfs::file::InitializeStaticFileDriverWithStatus<22>);
NFS_BIND_CODE(0x0088f236, nfs::file::ResetStaticFileDriver<22>);
NFS_DIAGNOSTIC_CODE(0x0088f236, nfs::file::ResetStaticFileDriver<22>);

NFS_BIND_CODE(0x0088de3f, nfs::file::InitializeStaticFileDriverWithStatus<23>);
NFS_DIAGNOSTIC_CODE(0x0088de3f, nfs::file::InitializeStaticFileDriverWithStatus<23>);
NFS_BIND_CODE(0x0088f241, nfs::file::ResetStaticFileDriver<23>);
NFS_DIAGNOSTIC_CODE(0x0088f241, nfs::file::ResetStaticFileDriver<23>);

NFS_BIND_CODE(0x0088de64, nfs::file::InitializeStaticFileDriverWithStatus<24>);
NFS_DIAGNOSTIC_CODE(0x0088de64, nfs::file::InitializeStaticFileDriverWithStatus<24>);
NFS_BIND_CODE(0x0088f24c, nfs::file::ResetStaticFileDriver<24>);
NFS_DIAGNOSTIC_CODE(0x0088f24c, nfs::file::ResetStaticFileDriver<24>);

NFS_BIND_CODE(0x0088de89, nfs::file::InitializeStaticFileDriverWithStatus<25>);
NFS_DIAGNOSTIC_CODE(0x0088de89, nfs::file::InitializeStaticFileDriverWithStatus<25>);
NFS_BIND_CODE(0x0088f257, nfs::file::ResetStaticFileDriver<25>);
NFS_DIAGNOSTIC_CODE(0x0088f257, nfs::file::ResetStaticFileDriver<25>);

NFS_BIND_CODE(0x0088deae, nfs::file::InitializeStaticFileDriverWithStatus<26>);
NFS_DIAGNOSTIC_CODE(0x0088deae, nfs::file::InitializeStaticFileDriverWithStatus<26>);
NFS_BIND_CODE(0x0088f262, nfs::file::ResetStaticFileDriver<26>);
NFS_DIAGNOSTIC_CODE(0x0088f262, nfs::file::ResetStaticFileDriver<26>);
