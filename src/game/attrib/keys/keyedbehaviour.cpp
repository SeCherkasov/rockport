#include "game/ai/ai_asset_names.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "game/attrib/keys/behaviour_maker_registry.h"
#include "game/runtime/original_data/objects.h"
#include "core/hash.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"
#include "game/attrib/instances/attrib.h"
#include "game/ai/vehicles/aivehicle.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x00422480: THIS/one DWORD pointer, RET4; native handle lifetime frame.
// Preserve per-use key/context reads, registry publication and six concrete
// indirect call shapes. The original has no own x87 operations. The native
// frame and true formal writes do not close deeper callbacks or caller graphs.

namespace nfs::attrib {

extern void ReleaseGoalHandleOnUnwind() __asm__(NFS_ASM_CODE(8814608));

namespace {
constexpr platform::NativeCleanupStep kGoalCleanupSteps[] = {
    {-1, &ReleaseGoalHandleOnUnwind},
};
constexpr platform::NativeCleanupPlan kGoalCleanupPlan(kGoalCleanupSteps);


template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

constinit MakerEntry fleePursuitMaker{};

struct FleePursuitMakerLocation {
    static __attribute__((always_inline)) inline ::nfs::Address Address() {
        return reinterpret_cast<::nfs::Address>(&fleePursuitMaker);
    }
};

template<auto NodeAddress, auto NameAddress, unsigned FactoryAddress>
void RegisterBehaviourMaker() {
    auto* const node = reinterpret_cast<MakerEntry*>(NodeAddress.Address());
    auto* const entry = static_cast<volatile MakerEntry*>(node);
    MakerEntry* volatile& head = BehaviourMakerRegistryHead();
    entry->key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    auto* const previous = head;
    entry->make = CodeAddress<BehaviourMaker*>(FactoryAddress);
    entry->next = previous;
    head = node;
}

enum class BehaviourMakerSlot : unsigned {
    None = 0x0090d898u,
    Traffic = 0x0090d880u,
    Patrol = 0x0090d828u,
    Pursuit = 0x0090d7a8u,
    StopShort = 0x0090d6e4u,
    Ram = 0x0090d7f8u,
    Pit = 0x0090d854u,
    PullOver = 0x0090d834u,
    HeadOnRam = 0x0090d778u,
    StaticRoadBlock = 0x0090d784u,
    HeliPursuit = 0x0090d70cu,
    HeliExit = 0x0090d754u,
    Racer = 0x0090d760u,
};

template<BehaviourMakerSlot Slot>
struct BehaviourMakerLocation {
    static __attribute__((always_inline)) inline ::nfs::Address Address() {
        static constinit MakerEntry entry{};
        return reinterpret_cast<::nfs::Address>(&entry);
    }
};

// MSVC's scalar deleting destructor: vtable slot zero, thiscall, one word.
using DeleteFn = void NFS_THISCALL(void* self, int flags);

// Vtable slots of the sub-object at +0x4C and of the entry found in the map.
using QueryFn = void* NFS_THISCALL(void* self);
using KindFn = int NFS_THISCALL(void* self);
using AdoptFn = void NFS_THISCALL(void* self, CollectionHandle* handle);

// 0x00407D50 is HandleBind<Bind_407d50> and 0x00402C80 is
// ValueCount<0x489212DA>, both file-local template instantiations of
// bind.cpp, so they are reached by address and with CodeAt.
using BindFn = CollectionHandle* NFS_THISCALL(CollectionHandle* self,
                                              void* source,
                                              unsigned unknown_0c,
                                              void* unknown_00);
using ValueCountFn = unsigned NFS_THISCALL(void* handle);

// 0x005D59F0, ours since stl/sortedmap.cpp: the value under a key, null when
// the key is not there.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x0045A7E0, ours since attrib/handlereset.cpp.
using SetFromRefFn = void NFS_THISCALL(CollectionHandle* self, void* ref);

inline constexpr unsigned kEntriesKey = 0x489212dau;
inline constexpr unsigned kFallbackKey = 0x75a2bcd7u;
inline constexpr unsigned kTypeIdentity = 0x004039e0u;

}  // namespace

// 0x00422480: retain the original FS frame, handle state and true E+4 word.
// FindValue overwrites the incoming wanted pointer slot with the target reply;
// the later virtual adoption call reloads that same slot. Keep the original
// native cleanup at inherited EBP-0x20, all NULL/default gates and callback order.
void NFS_THISCALL AIVehicle_SetGoal([[maybe_unused]] void* self,
                                  [[maybe_unused]] const unsigned* wanted) {
    asm volatile(
        ".byte 0x6a,0xff\n\t"  // 0x422480: push   0xffffffff
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x422482: mov    eax,fs:0x0
        ".byte 0x68\n\t"  // 0x422488: push the native frame handler.
        ".long %c[handler]\n\t"
        ".byte 0x50\n\t"  // 0x42248d: push   eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x42248e: mov    DWORD PTR fs:0x0,esp
        ".byte 0x83,0xec,0x14\n\t"  // 0x422495: sub    esp,0x14
        ".byte 0x53\n\t"  // 0x422498: push   ebx
        ".byte 0x55\n\t"  // 0x422499: push   ebp
        ".byte 0x56\n\t"  // 0x42249a: push   esi
        ".byte 0x8b,0x74,0x24,0x30\n\t"  // 0x42249b: mov    esi,DWORD PTR [esp+0x30]
        ".byte 0x57\n\t"  // 0x42249f: push   edi
        ".byte 0x8b,0xf9\n\t"  // 0x4224a0: mov    edi,ecx
        ".byte 0x8b,0x87,0xc4,0x00,0x00,0x00\n\t"  // 0x4224a2: mov    eax,DWORD PTR [edi+0xc4]
        ".byte 0x3b,0x06\n\t"  // 0x4224a8: cmp    eax,DWORD PTR [esi]
        ".byte 0x0f,0x84,0x42,0x01,0x00,0x00\n\t"  // 0x4224aa: je     0x4225f2
        ".byte 0x8b,0x8f,0xb8,0x00,0x00,0x00\n\t"  // 0x4224b0: mov    ecx,DWORD PTR [edi+0xb8]
        ".byte 0x85,0xc9\n\t"  // 0x4224b6: test   ecx,ecx
        ".byte 0x74,0x06\n\t"  // 0x4224b8: je     0x4224c0
        ".byte 0x8b,0x01\n\t"  // 0x4224ba: mov    eax,DWORD PTR [ecx]
        ".byte 0x6a,0x01\n\t"  // 0x4224bc: push   0x1
        ".byte 0xff,0x10\n\t"  // 0x4224be: call   DWORD PTR [eax]
        ".byte 0x8b,0x0e\n\t"  // 0x4224c0: mov    ecx,DWORD PTR [esi]
        ".byte 0x89,0x8f,0xc4,0x00,0x00,0x00\n\t"  // 0x4224c2: mov    DWORD PTR [edi+0xc4],ecx
        ".byte 0xa1\n\t"  // 0x4224c8: mov    eax,ds:0x90d8e8
        ".long " NFS_ASM_AT(behaviourMakerRegistryHead, +0x0, 0x0090d8e8) "\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x4224cd: test   eax,eax
        ".byte 0x8b,0x4f,0x34\n\t"  // 0x4224cf: mov    ecx,DWORD PTR [edi+0x34]
        ".byte 0x8b,0x36\n\t"  // 0x4224d2: mov    esi,DWORD PTR [esi]
        ".byte 0x74,0x0f\n\t"  // 0x4224d4: je     0x4224e5
        ".byte 0x39,0x30\n\t"  // 0x4224d6: cmp    DWORD PTR [eax],esi
        ".byte 0x0f,0x84,0xae,0x00,0x00,0x00\n\t"  // 0x4224d8: je     0x42258c
        ".byte 0x8b,0x40,0x08\n\t"  // 0x4224de: mov    eax,DWORD PTR [eax+0x8]
        ".byte 0x85,0xc0\n\t"  // 0x4224e1: test   eax,eax
        ".byte 0x75,0xf1\n\t"  // 0x4224e3: jne    0x4224d6
        ".byte 0x33,0xc0\n\t"  // 0x4224e5: xor    eax,eax
        ".byte 0x8b,0x57,0x4c\n\t"  // 0x4224e7: mov    edx,DWORD PTR [edi+0x4c]
        ".byte 0x8d,0x77,0x4c\n\t"  // 0x4224ea: lea    esi,[edi+0x4c]
        ".byte 0x8b,0xce\n\t"  // 0x4224ed: mov    ecx,esi
        ".byte 0x89,0x87,0xb8,0x00,0x00,0x00\n\t"  // 0x4224ef: mov    DWORD PTR [edi+0xb8],eax
        ".byte 0xff,0x52,0x08\n\t"  // 0x4224f5: call   DWORD PTR [edx+0x8]
        ".byte 0x8b,0x10\n\t"  // 0x4224f8: mov    edx,DWORD PTR [eax]
        ".byte 0x8b,0xc8\n\t"  // 0x4224fa: mov    ecx,eax
        ".byte 0xff,0x52,0x58\n\t"  // 0x4224fc: call   DWORD PTR [edx+0x58]
        ".byte 0x83,0xf8,0x01\n\t"  // 0x4224ff: cmp    eax,0x1
        ".byte 0x74,0x0e\n\t"  // 0x422502: je     0x422512
        ".byte 0x83,0xf8,0x02\n\t"  // 0x422504: cmp    eax,0x2
        ".byte 0x74,0x09\n\t"  // 0x422507: je     0x422512
        ".byte 0x83,0xf8,0x03\n\t"  // 0x422509: cmp    eax,0x3
        ".byte 0x0f,0x85,0xe0,0x00,0x00,0x00\n\t"  // 0x42250c: jne    0x4225f2
        ".byte 0x8b,0x47,0x34\n\t"  // 0x422512: mov    eax,DWORD PTR [edi+0x34]
        ".byte 0x8b,0x48,0x04\n\t"  // 0x422515: mov    ecx,DWORD PTR [eax+0x4]
        ".byte 0x68\n\t"  // 0x422518: push   0x4039e0
        ".long " NFS_ASM_CODE(4209120) "\n\t"
        ".byte 0xe8\n\t"  // 0x42251d: call   0x5d59f0
        ".long " NFS_ASM_CODE(6117872) " - . - 4\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x422522: test   eax,eax
        ".byte 0x89,0x44,0x24,0x34\n\t"  // 0x422524: mov    DWORD PTR [esp+0x34],eax
        ".byte 0x0f,0x84,0xc4,0x00,0x00,0x00\n\t"  // 0x422528: je     0x4225f2
        ".byte 0x8b,0x06\n\t"  // 0x42252e: mov    eax,DWORD PTR [esi]
        ".byte 0x8b,0xce\n\t"  // 0x422530: mov    ecx,esi
        ".byte 0xff,0x90,0x94,0x00,0x00,0x00\n\t"  // 0x422532: call   DWORD PTR [eax+0x94]
        ".byte 0x8b,0xd8\n\t"  // 0x422538: mov    ebx,eax
        ".byte 0x8b,0xcb\n\t"  // 0x42253a: mov    ecx,ebx
        ".byte 0xe8\n\t"  // 0x42253c: call   0x402c80
        ".long " NFS_ASM_CODE(4205696) " - . - 4\n\t"
        ".byte 0x33,0xf6\n\t"  // 0x422541: xor    esi,esi
        ".byte 0x56\n\t"  // 0x422543: push   esi
        ".byte 0x56\n\t"  // 0x422544: push   esi
        ".byte 0x56\n\t"  // 0x422545: push   esi
        ".byte 0x8d,0x4c,0x24,0x1c\n\t"  // 0x422546: lea    ecx,[esp+0x1c]
        ".byte 0x8b,0xe8\n\t"  // 0x42254a: mov    ebp,eax
        ".byte 0xe8\n\t"  // 0x42254c: call   0x407d50
        ".long " NFS_ASM_CODE(4226384) " - . - 4\n\t"
        ".byte 0x85,0xed\n\t"  // 0x422551: test   ebp,ebp
        ".byte 0x89,0x74,0x24,0x2c\n\t"  // 0x422553: mov    DWORD PTR [esp+0x2c],esi
        ".byte 0x76,0x4c\n\t"  // 0x422557: jbe    0x4225a5
        ".byte 0x8d,0xa4,0x24,0x00,0x00,0x00,0x00\n\t"  // 0x422559: lea    esp,[esp+0x0]
        ".byte 0x56\n\t"  // 0x422560: push   esi
        ".byte 0x68,0xda,0x12,0x92,0x48\n\t"  // 0x422561: push   0x489212da
        ".byte 0x8b,0xcb\n\t"  // 0x422566: mov    ecx,ebx
        ".byte 0xe8\n\t"  // 0x422568: call   0x454810
        ".long " NFS_ASM_CODE(4540432) " - . - 4\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x42256d: test   eax,eax
        ".byte 0x75,0x0a\n\t"  // 0x42256f: jne    0x42257b
        ".byte 0x6a,0x10\n\t"  // 0x422571: push   0x10
        ".byte 0xe8\n\t"  // 0x422573: call   0x6269b0
        ".long " NFS_ASM_CODE(6449584) " - . - 4\n\t"
        ".byte 0x83,0xc4,0x04\n\t"  // 0x422578: add    esp,0x4
        ".byte 0x8b,0x8f,0xc4,0x00,0x00,0x00\n\t"  // 0x42257b: mov    ecx,DWORD PTR [edi+0xc4]
        ".byte 0x39,0x08\n\t"  // 0x422581: cmp    DWORD PTR [eax],ecx
        ".byte 0x74,0x13\n\t"  // 0x422583: je     0x422598
        ".byte 0x46\n\t"  // 0x422585: inc    esi
        ".byte 0x3b,0xf5\n\t"  // 0x422586: cmp    esi,ebp
        ".byte 0x72,0xd6\n\t"  // 0x422588: jb     0x422560
        ".byte 0xeb,0x19\n\t"  // 0x42258a: jmp    0x4225a5
        ".byte 0x51\n\t"  // 0x42258c: push   ecx
        ".byte 0xff,0x50,0x04\n\t"  // 0x42258d: call   DWORD PTR [eax+0x4]
        ".byte 0x83,0xc4,0x04\n\t"  // 0x422590: add    esp,0x4
        ".byte 0xe9,0x4f,0xff,0xff,0xff\n\t"  // 0x422593: jmp    0x4224e7
        ".byte 0x83,0xc0,0x04\n\t"  // 0x422598: add    eax,0x4
        ".byte 0x50\n\t"  // 0x42259b: push   eax
        ".byte 0x8d,0x4c,0x24,0x14\n\t"  // 0x42259c: lea    ecx,[esp+0x14]
        ".byte 0xe8\n\t"  // 0x4225a0: call   0x45a7e0
        ".long " NFS_ASM_CODE(4564960) " - . - 4\n\t"
        ".byte 0x8b,0x44,0x24,0x14\n\t"  // 0x4225a5: mov    eax,DWORD PTR [esp+0x14]
        ".byte 0x85,0xc0\n\t"  // 0x4225a9: test   eax,eax
        ".byte 0x75,0x26\n\t"  // 0x4225ab: jne    0x4225d3
        ".byte 0x6a,0x00\n\t"  // 0x4225ad: push   0x0
        ".byte 0x68,0xd7,0xbc,0xa2,0x75\n\t"  // 0x4225af: push   0x75a2bcd7
        ".byte 0x8b,0xcb\n\t"  // 0x4225b4: mov    ecx,ebx
        ".byte 0xe8\n\t"  // 0x4225b6: call   0x454810
        ".long " NFS_ASM_CODE(4540432) " - . - 4\n\t"
        ".byte 0x85,0xc0\n\t"  // 0x4225bb: test   eax,eax
        ".byte 0x75,0x0a\n\t"  // 0x4225bd: jne    0x4225c9
        ".byte 0x6a,0x0c\n\t"  // 0x4225bf: push   0xc
        ".byte 0xe8\n\t"  // 0x4225c1: call   0x6269b0
        ".long " NFS_ASM_CODE(6449584) " - . - 4\n\t"
        ".byte 0x83,0xc4,0x04\n\t"  // 0x4225c6: add    esp,0x4
        ".byte 0x50\n\t"  // 0x4225c9: push   eax
        ".byte 0x8d,0x4c,0x24,0x14\n\t"  // 0x4225ca: lea    ecx,[esp+0x14]
        ".byte 0xe8\n\t"  // 0x4225ce: call   0x45a7e0
        ".long " NFS_ASM_CODE(4564960) " - . - 4\n\t"
        ".byte 0x8b,0x4c,0x24,0x34\n\t"  // 0x4225d3: mov    ecx,DWORD PTR [esp+0x34]
        ".byte 0x8b,0x11\n\t"  // 0x4225d7: mov    edx,DWORD PTR [ecx]
        ".byte 0x8d,0x44,0x24,0x10\n\t"  // 0x4225d9: lea    eax,[esp+0x10]
        ".byte 0x50\n\t"  // 0x4225dd: push   eax
        ".byte 0xff,0x52,0x18\n\t"  // 0x4225de: call   DWORD PTR [edx+0x18]
        ".byte 0x8d,0x4c,0x24,0x10\n\t"  // 0x4225e1: lea    ecx,[esp+0x10]
        ".byte 0xc7,0x44,0x24,0x2c,0xff,0xff,0xff,0xff\n\t"  // 0x4225e5: mov    DWORD PTR [esp+0x2c],0xffffffff
        ".byte 0xe8\n\t"  // 0x4225ed: call   0x45a430
        ".long " NFS_ASM_CODE(4564016) " - . - 4\n\t"
        ".byte 0x8b,0x4c,0x24,0x24\n\t"  // 0x4225f2: mov    ecx,DWORD PTR [esp+0x24]
        ".byte 0x5f\n\t"  // 0x4225f6: pop    edi
        ".byte 0x5e\n\t"  // 0x4225f7: pop    esi
        ".byte 0x5d\n\t"  // 0x4225f8: pop    ebp
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x4225f9: mov    DWORD PTR fs:0x0,ecx
        ".byte 0x5b\n\t"  // 0x422600: pop    ebx
        ".byte 0x83,0xc4,0x20\n\t"  // 0x422601: add    esp,0x20
        ".byte 0xc2,0x04,0x00\n\t"  // 0x422604: ret    0x4
        NFS_ASM_ENTRY(8814608)  // Original embedded entry 0x868010.
        ".byte 0x8d,0x4d,0xe0\n\t"  // 0x868010: lea    ecx,[ebp-0x20]
        ".byte 0xe9\n\t"  // 0x868013: jmp    0x407dc0
        ".long " NFS_ASM_CODE(4226496) " - . - 4\n\t"
        : : [handler] "i"(&platform::NativeCleanupHandler<kGoalCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory",
              "st", "st(1)", "st(2)", "st(3)",
              "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00422480, nfs::attrib::AIVehicle_SetGoal);
NFS_DIAGNOSTIC_CODE(0x00422480, nfs::attrib::AIVehicle_SetGoal);

// AIGoalNone
NFS_BIND_CODE(0x00884420, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::None>{}, NFS_COPY_LOCATION(rdata_00892BC4), 0x0043d4e0u>);
NFS_DIAGNOSTIC_CODE(0x00884420, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::None>{}, NFS_COPY_LOCATION(rdata_00892BC4), 0x0043d4e0u>);
// AIGoalTraffic
NFS_BIND_CODE(0x00884460, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Traffic>{}, NFS_COPY_LOCATION(rdata_00891530), 0x0043d540u>);
NFS_DIAGNOSTIC_CODE(0x00884460, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Traffic>{}, NFS_COPY_LOCATION(rdata_00891530), 0x0043d540u>);
// AIGoalPatrol
NFS_BIND_CODE(0x008844a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Patrol>{}, NFS_COPY_LOCATION(rdata_00891540), 0x0043d5a0u>);
NFS_DIAGNOSTIC_CODE(0x008844a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Patrol>{}, NFS_COPY_LOCATION(rdata_00891540), 0x0043d5a0u>);
// AIGoalPursuit
NFS_BIND_CODE(0x008844e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Pursuit>{}, NFS_COPY_LOCATION(rdata_0089092C), 0x0043d600u>);
NFS_DIAGNOSTIC_CODE(0x008844e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Pursuit>{}, NFS_COPY_LOCATION(rdata_0089092C), 0x0043d600u>);
// AIGoalStopShort
NFS_BIND_CODE(0x00884520, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::StopShort>{}, NFS_COPY_LOCATION(rdata_00892FD8), 0x0043d660u>);
NFS_DIAGNOSTIC_CODE(0x00884520, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::StopShort>{}, NFS_COPY_LOCATION(rdata_00892FD8), 0x0043d660u>);
// AIGoalRam
NFS_BIND_CODE(0x00884560, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Ram>{}, NFS_COPY_LOCATION(rdata_00892F00), 0x0043d6c0u>);
NFS_DIAGNOSTIC_CODE(0x00884560, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Ram>{}, NFS_COPY_LOCATION(rdata_00892F00), 0x0043d6c0u>);
// AIGoalPit
NFS_BIND_CODE(0x008845a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Pit>{}, NFS_COPY_LOCATION(rdata_00892F84), 0x0043d720u>);
NFS_DIAGNOSTIC_CODE(0x008845a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Pit>{}, NFS_COPY_LOCATION(rdata_00892F84), 0x0043d720u>);
// AIGoalPullOver
NFS_BIND_CODE(0x008845e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::PullOver>{}, NFS_COPY_LOCATION(rdata_00891624, 0x4), 0x0043bbb0u>);
NFS_DIAGNOSTIC_CODE(0x008845e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::PullOver>{}, NFS_COPY_LOCATION(rdata_00891624, 0x4), 0x0043bbb0u>);
// AIGoalHeadOnRam
NFS_BIND_CODE(0x00884620, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeadOnRam>{}, NFS_COPY_LOCATION(rdata_0089091C), 0x0043d780u>);
NFS_DIAGNOSTIC_CODE(0x00884620, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeadOnRam>{}, NFS_COPY_LOCATION(rdata_0089091C), 0x0043d780u>);
// AIGoalStaticRoadBlock
NFS_BIND_CODE(0x00884660, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::StaticRoadBlock>{}, NFS_COPY_LOCATION(rdata_00890904), 0x0043d7e0u>);
NFS_DIAGNOSTIC_CODE(0x00884660, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::StaticRoadBlock>{}, NFS_COPY_LOCATION(rdata_00890904), 0x0043d7e0u>);
// AIGoalFleePursuit
NFS_BIND_CODE(0x008846a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::FleePursuitMakerLocation{}, NFS_COPY_LOCATION(fleePursuitGoalName), 0x0043d840u>);
NFS_DIAGNOSTIC_CODE(0x008846a0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::FleePursuitMakerLocation{}, NFS_COPY_LOCATION(fleePursuitGoalName), 0x0043d840u>);
// AIGoalHeliPursuit
NFS_BIND_CODE(0x008846e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeliPursuit>{}, NFS_COPY_LOCATION(rdata_00891160), 0x0043d8a0u>);
NFS_DIAGNOSTIC_CODE(0x008846e0, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeliPursuit>{}, NFS_COPY_LOCATION(rdata_00891160), 0x0043d8a0u>);
// AIGoalHeliExit
NFS_BIND_CODE(0x00884720, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeliExit>{}, NFS_COPY_LOCATION(rdata_00891174), 0x0043d900u>);
NFS_DIAGNOSTIC_CODE(0x00884720, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::HeliExit>{}, NFS_COPY_LOCATION(rdata_00891174), 0x0043d900u>);
// AIGoalRacer
NFS_BIND_CODE(0x00884760, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Racer>{}, NFS_COPY_LOCATION(rdata_00891524), 0x0043d960u>);
NFS_DIAGNOSTIC_CODE(0x00884760, nfs::attrib::RegisterBehaviourMaker<
    nfs::attrib::BehaviourMakerLocation<nfs::attrib::BehaviourMakerSlot::Racer>{}, NFS_COPY_LOCATION(rdata_00891524), 0x0043d960u>);
