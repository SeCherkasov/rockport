#include "game/world/legacy/loadedrideinfo.h"
#include "game/world/legacy/loadedcar.h"
#include "game/world/legacy/loadedskin.h"
#include "game/world/legacy/loadedwheel.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
struct __attribute__((may_alias)) LoadedRideConstructionArguments {
    const unsigned* volatile ride;
    void* volatile car;
    void* volatile first;
    void* volatile skin;
};
static_assert(sizeof(LoadedRideConstructionArguments) == 16);
static_assert(offsetof(LoadedRideConstructionArguments, ride) == 0);
static_assert(offsetof(LoadedRideConstructionArguments, car) == 4);
static_assert(offsetof(LoadedRideConstructionArguments, first) == 8);
static_assert(offsetof(LoadedRideConstructionArguments, skin) == 12);
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
static_assert(offsetof(LoadedRideInfo, unk_354) + 0x20 == 0x374);
static_assert(offsetof(LoadedRideInfo, unk_354) + 0x9c == 0x3f0);
void* EmbeddedCar(LoadedRideInfo* ride) { return ride->unk_354; }
void* EmbeddedWheel(LoadedRideInfo* ride) { return ride->unk_354 + 0x20; }
void* EmbeddedSkin(LoadedRideInfo* ride) { return ride->unk_354 + 0x9c; }

void CopyRideAndBuildParts(LoadedRideInfo* self,
                          const volatile LoadedRideConstructionArguments& args) {
    // Native holds S+0C before REP MOVSD, then reads S+08 afterwards.
    void* first = args.first;
    __asm__ __volatile__("" : "+r"(first) : : "memory");
    ::nfs::CopyWords(self->ride_info, args.ride, 0xc4);
    void* car = args.car;
    __asm__ __volatile__("" : "+r"(car) : : "memory");
    LoadedCar::Construct(static_cast<LoadedCar*>(EmbeddedCar(self)),
                         self->ride_info, car, first);
    LoadedWheel::Construct(static_cast<LoadedWheel*>(EmbeddedWheel(self)), self->ride_info,
                           static_cast<unsigned char>(car != nullptr));
    // S+10 remains fresh until both preceding constructors have returned.
    LoadedSkin::Construct(static_cast<LoadedSkin*>(EmbeddedSkin(self)), self->ride_info,
                          car, args.skin);
}

void PublishRecordIdentity(LoadedRideInfo* self,
                           const volatile LoadedRideConstructionArguments& args) {
    const unsigned* source = args.ride;
    __asm__ __volatile__("" : "+r"(source) : : "memory");
    WordAt(self, offsetof(LoadedRideInfo, reference_count)) = 0;
    WordAt(self, offsetof(LoadedRideInfo, load_state)) = 0;
    WordAt(self, offsetof(LoadedRideInfo, seeded)) = 0;
    WordAt(self, offsetof(LoadedRideInfo, field_10)) = 0;
    const unsigned index = *reinterpret_cast<const volatile Word*>(source);
    const unsigned descriptors = *reinterpret_cast<const volatile Word*>(NFS_AT_INT(bss_009B09D8));
    WordAt(self, offsetof(LoadedRideInfo, car_descriptor)) = descriptors + index * 0xd0u;
    auto& nextSerial = *reinterpret_cast<volatile Word*>(NFS_AT_INT(data_00904A04));
    WordAt(self, offsetof(LoadedRideInfo, serial)) = nextSerial;
    nextSerial = nextSerial + 1u;
}

void PublishPartsAndName(LoadedRideInfo* self) {
    unsigned serial = WordAt(self, offsetof(LoadedRideInfo, serial));
    unsigned descriptor = WordAt(self, offsetof(LoadedRideInfo, car_descriptor));
    // Both format arguments were captured before the three link stores.
    __asm__ __volatile__("" : "+r"(serial), "+r"(descriptor) : : "memory");
    WordAt(self, offsetof(LoadedRideInfo, loaded_wheel)) = reinterpret_cast<unsigned>(EmbeddedWheel(self));
    WordAt(self, offsetof(LoadedRideInfo, loaded_skin)) = reinterpret_cast<unsigned>(EmbeddedSkin(self));
    WordAt(self, offsetof(LoadedRideInfo, loaded_car)) = reinterpret_cast<unsigned>(EmbeddedCar(self));
    ::nfs::str::Format(reinterpret_cast<char*>(self->unk_330),
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B505C)),
        reinterpret_cast<const char*>(descriptor), serial);
}
}  // namespace

LoadedRideInfo* LoadedRideInfo::ConstructIncoming(LoadedRideInfo* self,
    const volatile LoadedRideConstructionArguments* args) {
    __asm__ __volatile__("" : "+r"(self), "+r"(args) : : "memory");
    CopyRideAndBuildParts(self, *args);
    PublishRecordIdentity(self, *args);
    PublishPartsAndName(self);
    return self;
}

__attribute__((naked, noinline)) LoadedRideInfo* NFS_THISCALL
LoadedRideInfo::Construct(LoadedRideInfo*, const unsigned*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&LoadedRideInfo::ConstructIncoming) : "memory");
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00752d20, nfs::world::LoadedRideInfo::Construct);
NFS_DIAGNOSTIC_CODE(0x00752d20, nfs::world::LoadedRideInfo::Construct);
