#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/legacy/wworldpos.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::world {
long double Fade_73c9f0(float mix, [[maybe_unused]] unsigned unused);;
using Fade_73c9f0Fn = long double(float mix, [[maybe_unused]] unsigned unused);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::math {
float* QuaternionAxisZ(const float* quaternion, float* result);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// Bodies from the x87 queue of wave 3 (agent 6).

namespace nfs::world {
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

// 0x0072A990, 153 bytes. Arms entry `index` of the table at `self`:
// builds a 0x50-byte record on the stack and copies it (`rep movs` at
// 0x0072A9D8) to self + index * 0x50 + 0x40. Only five words of the
// record are set -- +0x00 `a`, +0x04 `b`, +0x08 `c`, +0x10 `value` and
// +0x4C zero; the rest is whatever the frame held, so only the set words
// are written here. Marks self + 0x1D0 + index * 4 and +0x0C of the
// 12-byte entry at self + index * 12. The callback at +0x8C of the record
// (always the zero just copied) is called with (index, self) when set,
// else +0x04 of the 12-byte entry is cleared. Finally the flag at +0x0C
// is cleared when `value` < 0.01 (0x00890DC4): `test ah,0x5` + `jp` at
// 0x0072AA14 leaves it on greater, equal and unordered. Thiscall, five
// stack words, `ret 0x14`.
using CallbackFn72a990 = void(int index, void* self);

void NFS_THISCALL Arm_72a990(void* self, int index, float value,
                             unsigned a, unsigned b, unsigned c) {
    unsigned char* const record =
        static_cast<unsigned char*>(self) + index * 0x50;
    At<unsigned>(record, 0x40) = a;
    At<unsigned>(record, 0x44) = b;
    At<unsigned>(record, 0x48) = c;
    At<float>(record, 0x50) = value;
    At<CallbackFn72a990*>(record, 0x8c) = nullptr;
    unsigned char* const entry =
        static_cast<unsigned char*>(self) + index * 12;
    At<unsigned>(self, 0x1d0 + index * 4) = 1;
    At<unsigned>(entry, 0xc) = 1;
    CallbackFn72a990* const callback =
        At<CallbackFn72a990*>(record, 0x8c);
    if (callback != nullptr) {
        callback(index, self);
    } else {
        At<unsigned>(entry, 0x4) = 0;
    }
    if (At<float>(record, 0x50) < NFS_OBJ(earlySharedFloat0p01)) {
        At<unsigned>(entry, 0xc) = 0;
    }
}

// 0x0074D430, 216 bytes. Asks the "PVehicle" factory (0x0089121C) for a
// car for this state. A zero key falls back to the name at 0x008F86AC
// (0x00454640). The heading is the Z axis of the quaternion at +0x30
// (0x005CA870 into three floats at [esp+0x8]). The request is the
// 0x30-byte block at [esp+0x1C] (entry - 0x30), filled field by field
// where MSVC inlined the constructor: +0x00 the type name (0x004040F0),
// +0x04 0xA6B47FAC, +0x08 itself, +0x0C never written (zero here),
// +0x10 6, +0x14 the key, +0x18 the heading, +0x1C `self`, +0x20..+0x28
// zero, +0x2C 2. The handler list at 0x0092C66C is walked for the hash
// (0x005CC240); the match gets the first three words of the request by
// value in a 16-byte block (`sub esp,0x10` at 0x0074D4E5, the fourth
// word unwritten) and its answer is returned; no match answers null.
// Thiscall, one stack word, `ret 0x4`.
using KeyFn74d430 = unsigned(const char* text);
using AxisFn74d430 = float*(const float* quaternion, float* result);
using TypeNameFn74d430 = void*(void* request);
using HashFn74d430 = unsigned(const char* text);
using HandlerFn74d430 = void*(unsigned name, unsigned kind, void* request,
                              unsigned unused);

void* NFS_THISCALL Spawn_74d430(void* self, unsigned key) {
    if (key == 0) {
        key = ::nfs::Named<KeyFn74d430>(&::nfs::HashString)(
            ::nfs::race::RuntimeLaunchOptions::Current().rivalCarName);
    }
    alignas(4) float heading[3];
    alignas(4) unsigned char request[0x30];
    static_assert(sizeof(request) == 0x30);
    ::nfs::Named<AxisFn74d430>(&::nfs::math::QuaternionAxisZ)(
        reinterpret_cast<const float*>(static_cast<unsigned char*>(self) +
                                       0x30),
        heading);
    ::nfs::CodeAt<TypeNameFn74d430>(0x004040f0u)(request);
    At<unsigned>(request, 0x04) = 0xa6b47facu;
    At<void*>(request, 0x08) = request;
    At<unsigned>(request, 0x0c) = 0;
    At<unsigned>(request, 0x10) = 6;
    At<unsigned>(request, 0x14) = key;
    At<void*>(request, 0x18) = heading;
    At<void*>(request, 0x1c) = self;
    At<unsigned>(request, 0x20) = 0;
    At<unsigned>(request, 0x24) = 0;
    At<unsigned>(request, 0x28) = 0;
    At<unsigned>(request, 0x2c) = 2;
    const unsigned hash = ::nfs::Named<HashFn74d430>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
    for (void* node = NFS_OBJ(bss_0092C66C); node != nullptr;
         node = At<void*>(node, 0x8)) {
        if (At<unsigned>(node, 0x0) == hash) {
            return At<HandlerFn74d430*>(node, 0x4)(
                At<unsigned>(request, 0x0), 0xa6b47facu, request, 0);
        }
    }
    return nullptr;
}

// 0x007539D0, 226 bytes. A parameter-map value at (across, down), clamped
// to the level the map allows. With neither the flag at 0x009B0FB9 nor a
// pending job (0x0078EBA0) the override at 0x009B0A48 decides first:
// above zero (0x00890968) it is the answer (`test ah,0x41` + `je` at
// 0x007539F1: strictly greater), below zero the answer is zero (`test
// ah,0x5` + `jp` at 0x00753A02 lets equal and unordered through). Else
// the sample (0x0073C9F0, wide, rounded by `fstp` at 0x00753A20), squared
// and rounded again under the flag or a pending job, is weighed against
// the layer at 0x009B2A9C: its cell offset (0x0074B5C0, thiscall, `ret
// 0x8`) is published at 0x009B2AA8, the limit is the float at the cell
// plus word +0x04 of the table at +0x10 (zero when either is null), and
// a sample strictly above it (`test ah,0x41` + `je` at 0x00753A83)
// answers zero; otherwise the answer is the float at the cell plus word
// +0x00 of the table, zero again when either is null. Every exit loads a
// DWORD. cdecl, ret.
using PendingFn7539d0 = unsigned char();
// The coordinates are passed on as the words they are (`push ebx; push
// edi`), never through the coprocessor.
using SampleFn7539d0 = long double(float across, unsigned down);
using CellFn7539d0 = int NFS_THISCALL(void* self, unsigned across,
                                      unsigned down);

float Clamp_7539d0(float acrossValue, float downValue) {
    const unsigned across = __builtin_bit_cast(unsigned, acrossValue);
    const unsigned down = __builtin_bit_cast(unsigned, downValue);
    if (NFS_OBJ(onlineManagerStorage, .field_19) == 0 &&
        ::nfs::CodeAt<PendingFn7539d0>(0x0078eba0u)() == 0) {
        const float level = Global<float>(::nfs::world::kRainIntensityOverride.Address());
        if (level > NFS_OBJ(sharedFloatZero)) {
            return level;
        }
        if (level < NFS_OBJ(sharedFloatZero)) {
            return NFS_OBJ(sharedFloatZero);
        }
    }
    volatile float sample =
        ::nfs::Named<::nfs::world::Fade_73c9f0Fn>(&::nfs::world::Fade_73c9f0)(acrossValue, down);
    if (NFS_OBJ(onlineManagerStorage, .field_19) != 0 ||
        ::nfs::CodeAt<PendingFn7539d0>(0x0078eba0u)() != 0) {
        const float value = sample;
        sample = value * value;
    }
    void* const layer = NFS_OBJ(bss_009B2A90, .field_0C);
    if (layer == nullptr) {
        return NFS_OBJ(sharedFloatZero);
    }
    const int cell =
        ::nfs::CodeAt<CellFn7539d0>(0x0074b5c0u)(layer, across, down);
    reinterpret_cast<int&>(NFS_OBJ(bss_009B2A90, .field_18_bits)) = cell;
    float limit;
    unsigned address = 0;
    if (cell != 0) {
        address = At<unsigned>(At<void*>(layer, 0x10), 0x4) +
                  static_cast<unsigned>(cell);
    }
    if (address != 0) {
        limit = *reinterpret_cast<const float*>(address);
    } else {
        limit = NFS_OBJ(sharedFloatZero);
    }
    if (sample > limit) {
        return NFS_OBJ(sharedFloatZero);
    }
    if (cell == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    address = At<unsigned>(At<void*>(layer, 0x10), 0x0) +
              static_cast<unsigned>(cell);
    if (address == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    return *reinterpret_cast<const float*>(address);
}

namespace {

// One pass of 0x00740320: every node of the ring whose kind equals `kind`
// (or `other`) is appended to the array at +0x1C. The kind is read from
// the absolute address 4 -- `cmp DWORD PTR ds:0x4,edx` at 0x00740340 --
// once per node, exactly as the original does; the read is kept, not
// folded, so a non-empty ring faults where the original faults.
void CollectKind_740320(void* self, unsigned kind, unsigned other) {
    for (void* node = At<void*>(self, 0x0); node != self;
         node = At<void*>(node, 0x0)) {
        const unsigned seen =
            *::nfs::OpaqueAt<volatile unsigned>(0x00000004u);
        if (seen == kind || seen == other) {
            const unsigned count = At<unsigned>(self, 0x8);
            At<void*>(self, 0x1c + count * 4) = node;
            At<unsigned>(self, 0x8) = count + 1;
        }
    }
}

}  // namespace

// 0x00740320, 250 bytes. Rebuilds the array at +0x1C from the ring headed
// at `self`, bucketed by kind: 1, then 2, then 5 or 6, then 3, then 4,
// the running count at +0x08 recorded after each of the first four passes
// in +0x0C, +0x10, +0x14 and +0x18. +0x08, +0x0C, +0x14 and +0x18 are
// cleared first (+0x10 is not). Thiscall, no stack words, `ret`.
void NFS_THISCALL Bucket_740320(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    CollectKind_740320(self, 1, 1);
    At<unsigned>(self, 0xc) = At<unsigned>(self, 0x8);
    CollectKind_740320(self, 2, 2);
    At<unsigned>(self, 0x10) = At<unsigned>(self, 0x8);
    CollectKind_740320(self, 5, 6);
    At<unsigned>(self, 0x14) = At<unsigned>(self, 0x8);
    CollectKind_740320(self, 3, 3);
    At<unsigned>(self, 0x18) = At<unsigned>(self, 0x8);
    CollectKind_740320(self, 4, 4);
}

// 0x00755340, 261 bytes. Swaps the player's car for the named one. Needs a
// player list (0x0092D884 non-zero and a first entry at [0x0092D87C]) whose
// entry answers a simable through slot +0x04; any null answers false.
// The simable's slot +0x64 (thiscall, one word: the callee pops it, the
// frame offsets after it prove so) fills the 0x40-byte block at
// [esp+0x40] (entry - 0x40, up to the frame end). The request is the
// 0x30-byte block below it (entry - 0x70), filled as in 0x0074D430 but
// with its own layout: +0x00 the type name (0x004040F0), +0x04 0xA6B47FAC,
// +0x08 itself, +0x0C never written (zero here), +0x10 zero, +0x14 the key
// of `name` (0x00454640), +0x18 block + 0x20, +0x1C block + 0x30, +0x20
// zero, +0x24 `self`, +0x28 zero, +0x2C 2. The "PVehicle" factory (hash
// of 0x0089121C by 0x005CC240) is asked through 0x0041CB10 (cdecl, four
// words: hash and the first three request words; the fifth word on the
// stack is the leftover argument of 0x00454640, not read). A null car
// answers false; otherwise the car gets the player entry again through
// slot +0x0C (zero when the list is now empty), the old simable is
// released through slot +0x08, and the answer is true. Thiscall, one
// stack word, `ret 0x4`.
using KeyFn755340 = unsigned(const char* text);
using TypeNameFn755340 = void*(void* request);
using HashFn755340 = unsigned(const char* text);
using CreateFn755340 = void*(unsigned hash, unsigned typeName,
                             unsigned kind, void* request);
using SimableFn755340 = void* NFS_THISCALL(void* player);
using FetchFn755340 = void NFS_THISCALL(void* simable, void* block);
using ReleaseFn755340 = void NFS_THISCALL(void* simable);
using AttachFn755340 = void NFS_THISCALL(void* car, void* player);

bool NFS_THISCALL SwitchPlayerVehicle_755340(void* self, const char* name) {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) {
        return false;
    }
    void* const player = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    if (player == nullptr) {
        return false;
    }
    void* const simable =
        (*static_cast<SimableFn755340***>(player))[0x4 / 4](player);
    if (simable == nullptr) {
        return false;
    }
    alignas(4) unsigned char block[0x40];
    static_assert(sizeof(block) == 0x40);
    (*static_cast<FetchFn755340***>(simable))[0x64 / 4](simable, block);
    const unsigned key = ::nfs::Named<KeyFn755340>(&::nfs::HashString)(name);
    alignas(4) unsigned char request[0x30];
    static_assert(sizeof(request) == 0x30);
    ::nfs::CodeAt<TypeNameFn755340>(0x004040f0u)(request);
    At<unsigned>(request, 0x04) = 0xa6b47facu;
    At<void*>(request, 0x08) = request;
    At<unsigned>(request, 0x0c) = 0;
    At<unsigned>(request, 0x10) = 0;
    At<unsigned>(request, 0x14) = key;
    At<void*>(request, 0x18) = block + 0x20;
    At<void*>(request, 0x1c) = block + 0x30;
    At<unsigned>(request, 0x20) = 0;
    At<void*>(request, 0x24) = self;
    At<unsigned>(request, 0x28) = 0;
    At<unsigned>(request, 0x2c) = 2;
    const unsigned hash = ::nfs::Named<HashFn755340>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
    void* const car = ::nfs::CodeAt<CreateFn755340>(0x0041cb10u)(
        hash, At<unsigned>(request, 0x0), At<unsigned>(request, 0x4),
        At<void*>(request, 0x8));
    if (car == nullptr) {
        return false;
    }
    void* attached = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        attached = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    }
    (*static_cast<AttachFn755340***>(car))[0xc / 4](car, attached);
    (*static_cast<ReleaseFn755340***>(simable))[0x8 / 4](simable);
    return true;
}

// 0x00779310, 278 bytes. WWorldPos::FindClosestFace: finds the nearest
// collision face along the segment (`start`, `end`) among the instances of
// `instances` (a vector: begin +0x04, end +0x08). The word at +0x32 is
// counted up and the found bit 0 of the dword at +0x30 cleared (the dword
// is re-read after the count, and cleared again after the matrix). The
// segment matrix fills the 0x40-byte block at the frame end (0x00767A80,
// cdecl, three words); failing that nothing more happens. Each instance
// is tried by 0x0076CC10 (thiscall, `ret 0x14`) on the 0x38-byte query
// object at entry - 0x78: +0x00 zero and +0x04 3, set once before the
// walk, and the 0x30-byte face record at +0x08, whose bytes +0x2C/+0x2D
// are cleared before every try; its distance lands in the slot below the
// best one. A face strictly nearer (`test ah,0x5` + `jp` at 0x007793C5:
// unordered keeps the best) sets bit 0, is copied into the first 0x30
// bytes of `self` (`rep movs` at 0x007793DD), and the surface word of its
// instance -- at +0x1C of the instance, row base word +0x06, entry +0x10 +
// 4 * face byte +0x2C, plus word +0x02 -- goes to +0x38. The best
// distance starts at the raw word 0x7E967699 and is carried as a word.
// The answer is always false (`xor al,al` on both exits). Thiscall, three
// stack words, `ret 0xc`.
bool NFS_THISCALL FindClosestFace_779310(void* self, void* instances,
                                         const void* start,
                                         const void* end) {
    // Preserve the original partial publications, raw frame and x87 status gate.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x80\n\t"
        "push ebp\n\t"
        "mov ebp,ecx\n\t"
        "inc WORD PTR [ebp+0x32]\n\t"
        "mov edx,DWORD PTR [ebp+0x30]\n\t"
        "mov ecx,DWORD PTR [esp+0x90]\n\t"
        "push esi\n\t"
        "mov esi,0xfffffffe\n\t"
        "and edx,esi\n\t"
        "lea eax,[esp+0x48]\n\t"
        "push eax\n\t"
        "mov DWORD PTR [ebp+0x30],edx\n\t"
        "mov edx,DWORD PTR [esp+0x94]\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "call " NFS_ASM_CODE(7764608) "\n\t"
        "add esp,0xc\n\t"
        "test al,al\n\t"
        "je .Lclosest_779419_%=\n\t"
        "mov ecx,DWORD PTR [ebp+0x30]\n\t"
        "and ecx,esi\n\t"
        "mov esi,DWORD PTR [esp+0x8c]\n\t"
        "mov DWORD PTR [ebp+0x30],ecx\n\t"
        "mov eax,DWORD PTR [esi+0x8]\n\t"
        "push ebx\n\t"
        "mov ebx,DWORD PTR [esi+0x4]\n\t"
        "cmp ebx,eax\n\t"
        "mov DWORD PTR [esp+0x10],0x7e967699\n\t"
        "je .Lclosest_779418_%=\n\t"
        "mov DWORD PTR [esp+0x14],0x0\n\t"
        "mov DWORD PTR [esp+0x18],0x3\n\t"
        "push edi\n\t"
        ".Lclosest_779387_%=:\n\t"
        "mov edx,DWORD PTR [ebx]\n\t"
        "lea eax,[esp+0x10]\n\t"
        "push eax\n\t"
        "mov eax,DWORD PTR [esp+0xa0]\n\t"
        "lea ecx,[esp+0x24]\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x60]\n\t"
        "push ecx\n\t"
        "lea ecx,[esp+0x2c]\n\t"
        "mov BYTE PTR [esp+0x60],0x0\n\t"
        "mov BYTE PTR [esp+0x61],0x0\n\t"
        "call " NFS_ASM_CODE(7785488) "\n\t"
        "test al,al\n\t"
        "je .Lclosest_779409_%=\n\t"
        "fld DWORD PTR [esp+0x10]\n\t"
        "fcomp DWORD PTR [esp+0x14]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp .Lclosest_779409_%=\n\t"
        "mov edi,DWORD PTR [ebp+0x30]\n\t"
        "mov eax,DWORD PTR [ebx]\n\t"
        "or edi,0x1\n\t"
        "mov DWORD PTR [ebp+0x30],edi\n\t"
        "mov ecx,0xc\n\t"
        "lea esi,[esp+0x20]\n\t"
        "mov edi,ebp\n\t"
        "rep movsd\n\t"
        "mov eax,DWORD PTR [eax+0x1c]\n\t"
        "movzx ecx,WORD PTR [eax+0x6]\n\t"
        "movzx edx,BYTE PTR [ebp+0x2c]\n\t"
        "mov esi,DWORD PTR [esp+0x94]\n\t"
        "add ecx,eax\n\t"
        "movzx eax,WORD PTR [eax+0x2]\n\t"
        "lea ecx,[ecx+edx*4+0x10]\n\t"
        "mov edx,DWORD PTR [eax+ecx*1]\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "mov DWORD PTR [ebp+0x38],edx\n\t"
        "mov DWORD PTR [esp+0x14],eax\n\t"
        ".Lclosest_779409_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x8]\n\t"
        "add ebx,0x4\n\t"
        "cmp ebx,eax\n\t"
        "jne .Lclosest_779387_%=\n\t"
        "pop edi\n\t"
        ".Lclosest_779418_%=:\n\t"
        "pop ebx\n\t"
        ".Lclosest_779419_%=:\n\t"
        "pop esi\n\t"
        "xor al,al\n\t"
        "pop ebp\n\t"
        "add esp,0x80\n\t"
        "ret 0xc\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072a990, nfs::world::Arm_72a990);
NFS_DIAGNOSTIC_CODE(0x0072a990, nfs::world::Arm_72a990);
NFS_BIND_CODE(0x0074d430, nfs::world::Spawn_74d430);
NFS_DIAGNOSTIC_CODE(0x0074d430, nfs::world::Spawn_74d430);
NFS_BIND_CODE(0x007539d0, nfs::world::Clamp_7539d0);
NFS_DIAGNOSTIC_CODE(0x007539d0, nfs::world::Clamp_7539d0);
NFS_BIND_CODE(0x00740320, nfs::world::Bucket_740320);
NFS_DIAGNOSTIC_CODE(0x00740320, nfs::world::Bucket_740320);
NFS_BIND_CODE(0x00755340, nfs::world::SwitchPlayerVehicle_755340);
NFS_DIAGNOSTIC_CODE(0x00755340, nfs::world::SwitchPlayerVehicle_755340);
NFS_BIND_CODE(0x00779310, nfs::world::FindClosestFace_779310);
NFS_DIAGNOSTIC_CODE(0x00779310, nfs::world::FindClosestFace_779310);
