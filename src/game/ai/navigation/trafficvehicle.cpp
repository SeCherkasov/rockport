#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/sim/object_index_storage.h"
#include "core/hash.h"
#include "game/ai/navigation/aitrafficmanager.h"

#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}

namespace nfs::ai {
namespace {
using Word __attribute__((may_alias)) = unsigned;
volatile Word& TrafficWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
template <class Function>
Function* TrafficSlot(unsigned object, unsigned offset) {
    const unsigned table = TrafficWord(object);
    return reinterpret_cast<Function*>(TrafficWord(table + offset));
}
using VehicleFlag = unsigned char NFS_THISCALL(void*);
using VehicleModel = unsigned NFS_THISCALL(void*);
using VehiclePart = void* NFS_THISCALL(void*);
using VehicleCommand = void NFS_THISCALL(void*);

// The vectors immediately precede the request, as in the native frame.
// Unknown request words are left for the request constructor/provider.
struct TrafficVehicleRequestStorage {
    unsigned forward[3];
    unsigned still[3];
    unsigned request[12];
};
static_assert(sizeof(TrafficVehicleRequestStorage) == 0x48);
static_assert(offsetof(TrafficVehicleRequestStorage, request) == 0x18);

// The handler consumes a sixteen-byte value. Only its first three words are
// published by this caller; the fourth physical word stays untouched.
__attribute__((naked, noipa)) void* DispatchTrafficVehicleRequest(
        unsigned, unsigned, unsigned, void*) {
    __asm__ volatile(
        "subl $16,%%esp\n\t"
        "movl 24(%%esp),%%eax\n\tmovl %%eax,(%%esp)\n\t"
        "movl 28(%%esp),%%eax\n\tmovl %%eax,4(%%esp)\n\t"
        "movl 32(%%esp),%%eax\n\tmovl %%eax,8(%%esp)\n\t"
        "call *20(%%esp)\n\taddl $16,%%esp\n\tret"
        : : : "memory");
}
}  // namespace

int NFS_THISCALL AITrafficManager::NeedsTraffic(AITrafficManager* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned head = TrafficWord(owner + 0x94u);
    unsigned node = TrafficWord(head);
    unsigned idle = 0u;
    if (node != head) {
        do {
            const unsigned vehicle = TrafficWord(node + 8u);
            if (TrafficSlot<VehicleFlag>(vehicle, 0x88u)(
                    reinterpret_cast<void*>(vehicle)) == 0u &&
                TrafficSlot<VehicleFlag>(vehicle, 0x5cu)(
                    reinterpret_cast<void*>(vehicle)) == 0u) {
                ++idle;
            }
            node = TrafficWord(node);
        } while (node != TrafficWord(owner + 0x94u));
    }
    const unsigned population = TrafficWord(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    return population - idle < 20u ? 1 : 0;
}

unsigned* AITrafficManager::CountTrafficPopulation(
        unsigned*, void*, void*, unsigned, unsigned, unsigned) {
    // Borrow the actual six incoming words, including output/key/count cells.
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tcall %P0\n\t"
                     "addl $4,%%esp\n\tret"
                     : : "i"(&AITrafficManager::CountTrafficPopulationArguments)
                     : "memory");
}

unsigned* AITrafficManager::CountTrafficPopulationArguments(
        volatile unsigned* arguments) {
    const unsigned flags = arguments[4];
    const unsigned last = arguments[2];
    unsigned node = arguments[1];
    while (node != last) {
        const unsigned vehicle = TrafficWord(node + 8u);
        if ((flags & 0xffu) == 0u ||
            TrafficSlot<VehicleFlag>(vehicle, 0x88u)(
                reinterpret_cast<void*>(vehicle)) != 0u) {
            void* const instance = TrafficSlot<VehiclePart>(vehicle, 0x48u)(
                reinterpret_cast<void*>(vehicle));
            const unsigned key = attrib::HandleGetCollectionKey(
                static_cast<attrib::CollectionHandle*>(instance));
            if (key == arguments[3]) {
                const unsigned count = arguments[5];
                arguments[5] = count + 1u;
            }
        }
        node = TrafficWord(node);
    }
    const unsigned output = arguments[0];
    const unsigned key = arguments[3];
    TrafficWord(output) = key;
    // The first output store can alias the incoming count cell.
    const unsigned count = arguments[5];
    TrafficWord(output + 4u) = flags;
    TrafficWord(output + 8u) = count;
    return reinterpret_cast<unsigned*>(output);
}

void* AITrafficManager::FindOrCreateTrafficVehicle(
        AITrafficManager*, unsigned, unsigned) {
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                     "call %P0\n\taddl $8,%%esp\n\tret $8"
                     : : "i"(&AITrafficManager::FindOrCreateTrafficVehicleArguments)
                     : "memory");
}

void* AITrafficManager::FindOrCreateTrafficVehicleArguments(
        AITrafficManager* self, volatile unsigned* arguments) {
    const unsigned model = arguments[0];
    if (model == 0u) return nullptr;
    void* const available = self->FindAvailableTrafficVehicle(model);
    if (available != nullptr) return available;
    // Native reads this byte only after the search callbacks have returned.
    const unsigned char create =
        *reinterpret_cast<volatile unsigned char*>(arguments + 1u);
    if (create == 0u) return nullptr;
    return self->CreateTrafficVehicle(model);
}

void* AITrafficManager::FindAvailableTrafficVehicle(unsigned model) {
    const unsigned owner = reinterpret_cast<unsigned>(this);
    const unsigned head = TrafficWord(owner + 0x94u);
    unsigned node = TrafficWord(head);
    if (node == head) return nullptr;
    do {
        const unsigned vehicle = TrafficWord(node + 8u);
        if ((TrafficSlot<VehicleFlag>(vehicle, 0x88u)(
                 reinterpret_cast<void*>(vehicle)) == 0u ||
             TrafficSlot<VehicleFlag>(vehicle, 0x5cu)(
                 reinterpret_cast<void*>(vehicle)) != 0u) &&
            TrafficSlot<VehicleModel>(vehicle, 0x50u)(
                reinterpret_cast<void*>(vehicle)) == model) {
            return reinterpret_cast<void*>(vehicle);
        }
        node = TrafficWord(node);
    } while (node != TrafficWord(owner + 0x94u));
    return nullptr;
}

void* AITrafficManager::CreateTrafficVehicle(unsigned model) {
    using ConstructRequest = void*(void*);
    using AddVehicle = void NFS_THISCALL(void*, void*);
    TrafficVehicleRequestStorage storage;
    const unsigned vectors = reinterpret_cast<unsigned>(&storage);
    const unsigned request = reinterpret_cast<unsigned>(storage.request);
    TrafficWord(vectors + 0x00u) = 0u;
    TrafficWord(vectors + 0x04u) = 0u;
    TrafficWord(vectors + 0x08u) = 0x3f800000u;
    TrafficWord(vectors + 0x0cu) = 0u;
    TrafficWord(vectors + 0x10u) = 0u;
    TrafficWord(vectors + 0x14u) = 0u;
    CodeAt<ConstructRequest>(0x004040f0u)(reinterpret_cast<void*>(request));
    TrafficWord(request + 0x14u) = model;
    TrafficWord(request + 0x24u) = reinterpret_cast<unsigned>(this) + 0x50u;
    const unsigned requestType = TrafficWord(request);
    TrafficWord(request + 0x04u) = 0xa6b47facu;
    TrafficWord(request + 0x08u) = request;
    TrafficWord(request + 0x10u) = 1u;
    TrafficWord(request + 0x18u) = vectors;
    TrafficWord(request + 0x1cu) = vectors + 0xcu;
    TrafficWord(request + 0x20u) = 0u;
    TrafficWord(request + 0x28u) = 0u;
    TrafficWord(request + 0x2cu) = 0u;
    const unsigned key = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
    unsigned handler = TrafficWord(NFS_AT(bss_0092C66C));
    while (handler != 0u && TrafficWord(handler) != key) {
        handler = TrafficWord(handler + 8u);
    }
    if (handler == 0u) return nullptr;
    void* const vehicle = DispatchTrafficVehicleRequest(
        TrafficWord(handler + 4u), requestType, 0xa6b47facu,
        reinterpret_cast<void*>(request));
    if (vehicle == nullptr) return nullptr;
    const unsigned list = reinterpret_cast<unsigned>(this) + 0x2cu;
    TrafficSlot<AddVehicle>(list, 8u)(reinterpret_cast<void*>(list), vehicle);
    void* const face = stl::SortedFindValue8(
        reinterpret_cast<void*>(TrafficWord(reinterpret_cast<unsigned>(vehicle) + 4u)),
        CodeAddress(0x004040e0u));
    if (face == nullptr) return nullptr;
    void* const part = TrafficSlot<VehiclePart>(reinterpret_cast<unsigned>(face), 0xacu)(face);
    TrafficSlot<VehicleCommand>(reinterpret_cast<unsigned>(part), 0x8cu)(part);
    TrafficWord(reinterpret_cast<unsigned>(this) + 0x8cu) = 0u;
    return face;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0041ebd0, nfs::ai::AITrafficManager::NeedsTraffic);
NFS_DIAGNOSTIC_CODE(0x0041ebd0, nfs::ai::AITrafficManager::NeedsTraffic);
NFS_BIND_CODE(0x004253c0, nfs::ai::AITrafficManager::CountTrafficPopulation);
NFS_DIAGNOSTIC_CODE(0x004253c0, nfs::ai::AITrafficManager::CountTrafficPopulation);
NFS_BIND_CODE(0x00426380, nfs::ai::AITrafficManager::FindOrCreateTrafficVehicle);
NFS_DIAGNOSTIC_CODE(0x00426380, nfs::ai::AITrafficManager::FindOrCreateTrafficVehicle);
