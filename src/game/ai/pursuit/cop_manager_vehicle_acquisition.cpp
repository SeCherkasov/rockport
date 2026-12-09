#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/ai/pursuit/cop_manager_vehicle_acquisition.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"
#include "core/hash.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai::cop {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Table> const volatile Table& AcquisitionTable(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
#define ACQ_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define ACQ_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))

ACQ_FRAME unsigned ReadGate(AICopManager* owner) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tlea 0x54(%%esi),%%ecx\n\tmov (%%ecx),%%edx\n\t"
        "push $0\n\tcall *4(%%edx)"
        : "=&a"(reply) : "S"(owner), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", ACQ_X87);
    return reply;
}

// 41ECF8..41ED16: name hash is still pending when the cache range is
// captured and its result replaces the original caller's name word.
ACQ_FRAME void CaptureCache(AICopManager* owner, volatile unsigned& cell,
                            AcquisitionSearch& search) {
    const volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush (%%ebx)\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "mov 0xc8(%%esi),%%ecx\n\tmov 0xd0(%%esi),%%edx\n\tmov %%eax,(%%edi)\n\t"
        "lea (%%ecx,%%edx,4),%%edx\n\tadd $4,%%esp\n\tmov %%ecx,4(%%ebx)\n\tmov %%edx,8(%%ebx)"
        : : "S"(owner), "D"(&cell), "b"(&search), [anchor] "m"(anchor)
        : "eax", "ecx", "edx", "cc", "memory", ACQ_X87);
}
ACQ_FRAME bool MatchesModel(const char* name, volatile unsigned& wanted) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tpush %%esi\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "mov (%%edi),%%edx\n\tadd $4,%%esp\n\tcmp %%edx,%%eax\n\tsete %%al\n\tmovzbl %%al,%%eax"
        : "=&a"(reply) : "S"(name), "D"(&wanted), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", ACQ_X87);
    return reply != 0;
}

// 41ED82..41EE1A: retain the key/type/hash packets together. The request's
// unknown +0C word is deliberately not initialized by this owner.
ACQ_FRAME Factory* PrepareRequest(AICopManager* owner, const char* name,
                                  AcquisitionRequest& frame) {
    const volatile unsigned anchor = 0;
    unsigned held = reinterpret_cast<unsigned>(name);
    Factory* handler;
    unsigned factoryKey;
    asm volatile("lea %[anchor],%%eax\n\tpush %%ebx\n\t"
        "movl $0,0(%%esi)\n\tmovl $0,4(%%esi)\n\tmovl $0x3f800000,8(%%esi)\n\t"
        "movl $0,12(%%esi)\n\tmovl $0,16(%%esi)\n\tmovl $0,20(%%esi)\n\t"
        NFS_ASM_CALL_ATTRIB_KEY_HASH
        "mov %%eax,%%ebx\n\t"
        "lea 0x30(%%esi),%%eax\n\tpush %%eax\n\tcall " NFS_ASM_CODE(4210928) "\n\t"
        "mov %%ebx,0x44(%%esi)\n\tlea 0x5c(%%edi),%%edx\n\tmov %%edx,0x54(%%esi)\n\t"
        "mov 0x30(%%esi),%%edx\n\tmov %%edx,0x60(%%esi)\n\t"
        "push %[kind]\n\tmovl $0xa6b47fac,0x34(%%esi)\n\t"
        "lea 0x30(%%esi),%%eax\n\tmov %%eax,0x38(%%esi)\n\tmovl $2,0x40(%%esi)\n\t"
        "lea (%%esi),%%eax\n\tmov %%eax,0x48(%%esi)\n\tlea 12(%%esi),%%eax\n\tmov %%eax,0x4c(%%esi)\n\t"
        "movl $0,0x50(%%esi)\n\tmovl $0,0x58(%%esi)\n\tmovl $0,0x5c(%%esi)\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\tmov %c[handlers],%%edx\n\tadd $12,%%esp"
        : "=&d"(handler), "=&a"(factoryKey), "+b"(held)
        : "S"(&frame), "D"(owner), [anchor] "m"(anchor),
          [attrib_hash] "i"(&::nfs::HashString),
          [kind] "i"(NFS_AT(pVehicleFactoryName)),
          [handlers] "i"(NFS_AT(bss_0092C66C))
        : "ecx", "cc", "memory", ACQ_X87);
    frame.factoryKey = factoryKey;
    return handler;
}
// The fourth outgoing factory word is present but remains unwritten, exactly
// as at 41EE38..41EE4E. Read the target only after the packet publications.
ACQ_FRAME void* MakeVehicle(Factory* handler, AcquisitionRequest& frame) {
    const volatile unsigned anchor = 0;
    void* result;
    asm volatile("lea %[anchor],%%eax\n\tsub $16,%%esp\n\tmov 0x60(%%edi),%%eax\n\t"
        "mov %%eax,(%%esp)\n\tmovl $0xa6b47fac,4(%%esp)\n\t"
        "lea 0x30(%%edi),%%eax\n\tmov %%eax,8(%%esp)\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        : "=&a"(result) : "S"(handler), "D"(&frame), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", ACQ_X87);
    return result;
}
ACQ_FRAME void AdoptVehicle(AICopManager* owner, void* vehicle) {
    const volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tlea 0x2c(%%esi),%%ecx\n\tmov (%%ecx),%%edx\n\t"
        "push %%edi\n\tcall *8(%%edx)"
        : : "S"(owner), "D"(vehicle), [anchor] "m"(anchor)
        : "eax", "ecx", "edx", "cc", "memory", ACQ_X87);
}
ACQ_FRAME unsigned SoundChannel() {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tpush %[name]\n\tcall " NFS_ASM_CODE(6079040) "\n\tadd $4,%%esp"
        : "=&a"(reply) : [anchor] "m"(anchor), [name] "i"(NFS_AT(soundAIFactoryName))
        : "ecx", "edx", "cc", "memory", ACQ_X87);
    return reply;
}
// Keep reason4 pending through the handle callback; the constructor consumes
// that same reason and the returned handle (RET8), then publish the channel.
ACQ_FRAME void NotifySound(void* vehicle, unsigned* message, unsigned channel) {
    const volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%esi),%%edx\n\tpush $4\n\t"
        "mov %%esi,%%ecx\n\tcall *0x34(%%edx)\n\tpush %%eax\n\tmov %%edi,%%ecx\n\t"
        "call " NFS_ASM_CODE(4216448) "\n\tmov %%ebx,4(%%eax)\n\tmov %%eax,%%ecx\n\tcall %P[deliver]"
        : : "S"(vehicle), "D"(message), "b"(channel), [anchor] "m"(anchor),
          [deliver] "i"(&frontend::Hermes_Message_Deliver)
        : "eax", "ecx", "edx", "cc", "memory", ACQ_X87);
}
#undef ACQ_FRAME
#undef ACQ_X87
}  // namespace

void* VehicleAcquisition::FindCached() {
    CaptureCache(&manager, actualName, search);
    while (search.current != search.end) {
        void* const vehicle = *search.current;
        if (static_cast<unsigned char>(AcquisitionTable<AcquisitionVehicleTable>(vehicle).active(vehicle)) == 0) {
            void* const face = stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x004038e0u));
            if (face == nullptr || *AcquisitionTable<PursuitAITable>(face).targetKey(face) == 0) {
                const char* const name = AcquisitionTable<AcquisitionVehicleTable>(vehicle).name(vehicle);
                if (MatchesModel(name, actualName)) return vehicle;
            }
        }
        // Native samples count before base on every callback-completed lap.
        const unsigned count = *reinterpret_cast<const volatile unsigned*>(&manager.cachedVehicleCount);
        void** const base = *reinterpret_cast<void** const volatile*>(&manager.cachedVehicles);
        search.current = reinterpret_cast<void**>(reinterpret_cast<unsigned>(search.current) + 4u);
        search.end = reinterpret_cast<void**>(reinterpret_cast<unsigned>(base) + count * 4u);
    }
    return nullptr;
}

void* VehicleAcquisition::CreateVehicle() {
    Factory* handler = PrepareRequest(&manager, search.name, request);
    while (handler != nullptr) {
        if (*reinterpret_cast<const volatile unsigned*>(&handler->key) == request.factoryKey)
            return MakeVehicle(handler, request);
        handler = *reinterpret_cast<Factory* const volatile*>(&handler->next);
    }
    return nullptr;
}

void* VehicleAcquisition::AdoptAndNotify(void* vehicle) {
    AdoptVehicle(&manager, vehicle);
    void* const face = stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x004040e0u));
    if (face == nullptr) return nullptr;
    void* const ai = AcquisitionTable<AcquisitionVehicleTable>(face).ai(face);
    AcquisitionTable<VehicleAITable>(ai).reset(ai);
    const unsigned channel = SoundChannel();
    NotifySound(vehicle, request.message, channel);
    return face;
}

void* VehicleAcquisition::Run() {
    if (static_cast<unsigned char>(ReadGate(&manager)) == 0) return nullptr;
    // The gate may overwrite the original name argument. Capture only now;
    // later cache hashing replaces that same cell with the wanted hash.
    search.name = reinterpret_cast<const char*>(actualName);
    if (search.name == nullptr) return nullptr;
    void* vehicle = FindCached();
    if (vehicle == nullptr) {
        vehicle = CreateVehicle();
        if (vehicle == nullptr) return nullptr;
        vehicle = AdoptAndNotify(vehicle);
        if (vehicle == nullptr) return nullptr;
    }
    const unsigned reply = AcquisitionTable<AcquisitionVehicleTable>(vehicle).busy(vehicle);
    return static_cast<unsigned char>(reply) != 0 ? nullptr : vehicle;
}
}  // namespace nfs::ai::cop
