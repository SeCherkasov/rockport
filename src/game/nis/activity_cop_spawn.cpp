#include "game/sim/cinematic_storage.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/sim/registered_interface.h"
#include "game/nis/sequence_names.h"
#include "game/nis/nisactivity.h"
#include "game/frontend/legacy/feplayercardb.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::str { int Format(char*, const char*, ...); }
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }

namespace nfs::nis {
namespace {
using PostVehicle = void*(unsigned, unsigned, unsigned, unsigned);
using VehicleHandler = void*(unsigned, unsigned, unsigned);
using NameVehicle = void NFS_THISCALL(void*, unsigned, void*);
using ReleaseVehicle = void NFS_THISCALL(void*);
using QueryVehicle = unsigned char NFS_THISCALL(void*, volatile unsigned*);
using RequestType = void*(void*);
using ConstructRequest = void* NFS_THISCALL(void*, void*, unsigned, unsigned,
                                          void*, void*, unsigned, unsigned, unsigned);
struct __attribute__((may_alias)) VehicleRequest {
    unsigned volatile type;
    unsigned volatile parameterKey;
    void* volatile parameters;
    unsigned unknown0c;
    unsigned volatile ownerKind;
    unsigned volatile name;
    void* volatile direction;
    void* volatile position;
    unsigned volatile carried;
    void* volatile owner;
    unsigned volatile extra;
    unsigned volatile flags;

    void Initialize(void* owner, unsigned name, unsigned* vectors) {
        CodeAt<RequestType>(0x004040f0u)(this);
        parameters = this;
        direction = vectors;
        parameterKey = 0xa6b47facu;
        this->name = name;
        ownerKind = 5;
        position = vectors + 3;
        carried = 0;
        this->owner = owner;
        extra = 0;
        flags = 2;
    }
};
struct __attribute__((may_alias)) VehicleObject {
    void* volatile table;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) VehicleHandlerNode {
    unsigned volatile key;
    VehicleHandler* volatile handler;
    VehicleHandlerNode* volatile next;
};
static_assert(sizeof(VehicleRequest) == 0x30);
static_assert(offsetof(VehicleRequest, owner) == 0x24);
static_assert(offsetof(VehicleRequest, flags) == 0x2c);
static_assert(offsetof(VehicleObject, interfaces) == 4);
static_assert(sizeof(VehicleHandlerNode) == 0xc);

template<class T> T volatile& At(void* object, unsigned offset) {
    return *reinterpret_cast<T volatile*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class Function> Function* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Function*>(table, offset);
}
void* Director() { return *reinterpret_cast<void* volatile*>(::nfs::sim::CinematicDirectorAddress()); }
const char* CopOne() { return nis::kNumberedActorNames->leadCop; }
const char* VehicleClass() { return reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)); }
void* VehicleOwner(NISActivity* object) {
    return object ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + 0x58u) : nullptr;
}
void* FindInterface(void* object, unsigned key) {
    auto* const vehicle = static_cast<VehicleObject*>(object);
    return stl::SortedFindValue8(vehicle->interfaces, CodeAddress(key));
}
void ReleaseHeldVehicle(void* face) {
    if (void* held = FindInterface(face, 0x00405000u)) Slot<ReleaseVehicle>(held, 0x10u)(held);
}
void NameFace(void* face, const char* label) {
    void* const director = Director();
    const unsigned key = HashString(label);
    Slot<NameVehicle>(director, 4)(director, key, face);
    ReleaseHeldVehicle(face);
}
void NameNumberedFace(void* face, unsigned number) {
    char label[0x20];
    str::Format(label, nis::kNumberedActorNames->copFormat, number);
    NameFace(face, label);
}
void* Post(VehicleRequest* request) {
    // The three words are copied before hashing, which can call game code.
    const unsigned type = request->type;
    const unsigned key = request->parameterKey;
    const unsigned parameters = reinterpret_cast<unsigned>(request->parameters);
    const unsigned vehicleClass = HashString(VehicleClass());
    return CodeAt<PostVehicle>(0x0041cb10u)(vehicleClass, type, key, parameters);
}
void* PostExtra(VehicleRequest& request) {
    const unsigned type = request.type;
    const unsigned vehicleClass = HashString(VehicleClass());
    auto* node = *reinterpret_cast<VehicleHandlerNode* volatile*>(NFS_AT(bss_0092C66C));
    while (node) {
        if (node->key == vehicleClass) {
            return node->handler(type, 0xa6b47facu, reinterpret_cast<unsigned>(&request));
        }
        node = node->next;
    }
    return nullptr;
}
unsigned TableFor(int kind) {
    switch (kind) {
        case 3: return Opaque(NFS_AT(data_008EC0F0, 0x20));
        case 4: return Opaque(NFS_AT(data_008EC0F0, 0x40));
        case 5: return Opaque(NFS_AT(data_008EC0F0, 0x60));
        case 6: return Opaque(NFS_AT(data_008EC0F0, 0x80));
        case 7: return Opaque(NFS_AT(data_008EC0F0, 0xa0));
        case 8: return Opaque(NFS_AT(data_008EC0F0, 0xc0));
        case 9: return Opaque(NFS_AT(data_008EC0F0, 0xe0));
        case 10: return Opaque(NFS_AT(data_008EC0F0, 0x100));
        default: return Opaque(NFS_AT(data_008EC0F0));
    }
}
}  // namespace

void NISActivity::SpawnCopSet(int kind) {
    volatile unsigned word = static_cast<unsigned>(kind);
    SpawnCopSetArgument(word);
}
void NISActivity::SpawnCopSetArgument(volatile unsigned& word) {
    const int kind = static_cast<int>(word);
    if (kind == -1) return;
    unsigned vectors[6] = {0x3f800000u, 0, 0, 0, 0, 0};
    VehicleRequest request;

    if (kind == 0 || kind == 1) {
        request.Initialize(VehicleOwner(this), 0x9537acb7u, vectors);
        if (void* posted = Post(&request)) {
            if (void* face = FindInterface(posted, 0x004040e0u)) {
                // The physical argument is also used as a temporary hash-cell pointer.
                void* const director = Director();
                volatile unsigned key;
                word = reinterpret_cast<unsigned>(&key);
                const unsigned hash = HashString(CopOne());
                *reinterpret_cast<volatile unsigned*>(word) = hash;
                Slot<NameVehicle>(director, 4)(director, key, face);
                ReleaseHeldVehicle(face);
            }
        }
        if (kind != 1) return;
        word = 1;
        do {
            request.Initialize(VehicleOwner(this), 0x5d6e3e54u, vectors);
            if (void* posted = PostExtra(request)) {
                if (void* face = FindInterface(posted, 0x004040e0u)) {
                    NameNumberedFace(face, word + 1u);
                }
            }
            const unsigned next = word + 1u;
            word = next;
            if (static_cast<int>(next) >= 8) break;
        } while (true);
        return;
    }
    if (kind == 11) {
        void* const owner = VehicleOwner(this);
        const unsigned carried = reinterpret_cast<unsigned>(
            ::nfs::frontend::FEPlayerCarDB::CustomizationForName(
                reinterpret_cast<const char*>(NFS_AT(rdata_008B0668))));
        auto* const initialized = static_cast<VehicleRequest*>(CodeAt<ConstructRequest>(0x004105e0u)(
            &request, owner, 5, 0x7a49cccbu, vectors, vectors + 3, 2, carried, 0));
        void* const posted = Post(initialized);
        if (!posted || !static_cast<::nfs::sim::RegisteredInterface*>(posted)->FindAndPublishKey(
                ::nfs::CodeAddress(0x004040e0u), &word)) return;
        void* const face = reinterpret_cast<void*>(word);
        void* const director = Director();
        void* const directorTable = At<void*>(director, 0);
        unsigned key;
        sweep06::UCrc32_UCrc32(&key, CopOne());
        NameVehicle* const name = At<NameVehicle*>(directorTable, 4);
        name(director, key, face);
        if (CodeAt<QueryVehicle>(0x0040e1e0u)(face, &word)) {
            void* const held = reinterpret_cast<void*>(word);
            Slot<ReleaseVehicle>(held, 0x10u)(held);
        }
        return;
    }
    if (kind < 2 || kind > 10) return;
    word = TableFor(kind);
    for (unsigned index = 0; index < 8; ++index) {
        auto* const table = reinterpret_cast<const volatile unsigned*>(word);
        const unsigned name = table[index];
        request.Initialize(VehicleOwner(this), name, vectors);
        if (void* posted = Post(&request)) {
            if (void* face = FindInterface(posted, 0x004040e0u)) NameNumberedFace(face, index + 1u);
        }
    }
}
}  // namespace nfs::nis
