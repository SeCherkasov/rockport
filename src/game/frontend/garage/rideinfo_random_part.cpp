#include "game/car/original_data/car_resource_slots.h"
#include "game/init/build_identity.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/file/archives/chunk_loader.h"
#include "game/car/parts/carpart.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "game/car/parts/ride_part_catalogue.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

// Direct providers used by the owner body.
namespace nfs::frontend {
void ReportCode_513b50(void* screen, int code);
void* BuildRecordSummary_513bc0(void* destination, void* record);
}  // namespace nfs::frontend
namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
namespace nfs::memory {
void HeapFree(void* block);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::frontend {

namespace {

struct __attribute__((may_alias)) RandomPartArguments {
    volatile int drawCounter;
    volatile int upgrade;
};

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007596E0 (RideInfo::SetRandomPart in the reference map). Thiscall
// (self, slot, upgrade), `ret 0x8`. Up to fifteen draws: a random count
// of steps through the database's parts for this car and slot, the part
// landed on then tested against the refusals below, and the first one that
// passes is put on the car. A draw that lands on nothing starts the next
// walk from where the last one stopped.
using PartCountFn = int NFS_THISCALL(void* self, int model, int slot,
                                     unsigned key, int upgrade);
using RandomFn = unsigned(unsigned bound);
using NextPartFn = void* NFS_THISCALL(void* self, int model, int slot,
                                      unsigned key, void* cursor,
                                      int upgrade);
using BrandHashFn = unsigned NFS_THISCALL(const void* part);
using TextHashFn = unsigned(const char* text);
using SetPartFn = void* NFS_THISCALL(RideInfo* self, int slot, void* part,
                                     char refresh);

__attribute__((noinline, noipa, force_align_arg_pointer))
void BorrowRandomPart(RideInfo* self, RandomPartArguments* incoming) {
    auto* const ride = self;
    const int slot = incoming->drawCounter;
    void* const database = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    const int count = ::nfs::Named<PartCountFn>(
        &::nfs::frontend::CarPartCatalogue::CountParts)(
        database, At<int>(self, 0x0u), slot, 0u, incoming->upgrade);
    incoming->drawCounter = 0;
    void* part = nullptr;
    for (;;) {
        const int draw = incoming->drawCounter + 1;
        incoming->drawCounter = draw;
        if (draw >= 0x10) {
            break;
        }
        const int steps = static_cast<int>(
            ::nfs::Named<RandomFn>(&::nfs::math::RandomBelow)(
                static_cast<unsigned>(count))) + 1;
        for (int step = steps; step > 0; --step) {
            part = ::nfs::Named<NextPartFn>(&::nfs::frontend::CarPartDatabase_NewGetCarPart)(
                database, At<int>(self, 0x0u), slot, 0u, part,
                incoming->upgrade);
        }
        if (part == nullptr) {
            continue;
        }

        // 0x00759755. Slot 0x4D refuses kind 8 outright, and one brand
        // unless the byte behind 0x0056E2C0 is set; slot 0x4C refuses the
        // brand 0x03797533 when +0x308 is 2.
        if (slot == 0x4d) {
            if ((static_cast<::nfs::car::CarPart*>(part)->field_5 & 0x1fu) == 8u) {
                continue;
            }
            const unsigned brand =
                ::nfs::CodeAt<BrandHashFn>(0x0074d070u)(part);
            const unsigned forbiddenBrand =
                ::nfs::Named<TextHashFn>(&::nfs::str::Hash)(
                    reinterpret_cast<const char*>(NFS_AT(rdata_008B516C)));
            if (brand == forbiddenBrand &&
                ::nfs::init::BuildIdentity::BlackEditionFlag() == 0u) {
                continue;
            }
        } else if (slot == 0x4c && ride->field_308 == 2 &&
                   ::nfs::CodeAt<BrandHashFn>(0x0074d070u)(part) ==
                       0x03797533u) {
            continue;
        }

        // 0x007597A8: the table of parts never drawn, eight bytes a record
        // -- model, slot, part id -- walked by its id word, as the original
        // does, from 0x009038D4 while below 0x00904324.
        const int model = At<int>(self, 0x0u);
        const unsigned id =
            static_cast<unsigned>(static_cast<::nfs::car::CarPart*>(part)->field_2) << 16 |
            static_cast<::nfs::car::CarPart*>(part)->field_0;
        bool barred = false;
        for (const auto& exclusion : ::nfs::car::RandomRidePartExclusions()) {
            if (exclusion.model == model && exclusion.slot == slot && exclusion.partId == id) {
                barred = true;
                break;
            }
        }
        if (barred) {
            continue;
        }
        ::nfs::Named<SetPartFn>(&::nfs::frontend::RideInfo::SetPart)(
            self, slot, part, 1);
        return;
    }
}

__attribute__((naked, noipa))
void NFS_THISCALL RideInfo::SetRandomPart(RideInfo*, int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8"
                 :
                 : "i"(&BorrowRandomPart)
                 : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007596e0, nfs::frontend::RideInfo::SetRandomPart);
NFS_DIAGNOSTIC_CODE(0x007596e0, nfs::frontend::RideInfo::SetRandomPart);
