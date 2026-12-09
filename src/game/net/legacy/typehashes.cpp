#include "game/net/legacy/vehicle_fragment_keys.h"
#include "game/net/original_data/body_open_packet_name.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

// Native cached network kind hashes:18 stdcall out-pointer and18 cdecl value entries.
// Guard, native frame and family-specific cold/warm transport are retained.

namespace nfs::net {

// These cleanup entries live inside the corresponding native hash functions.
NFS_COPY_CODE(8919120);
NFS_COPY_CODE(8919152);
NFS_COPY_CODE(8919184);
NFS_COPY_CODE(8919216);

namespace {

struct HashGuardMetadata {
    platform::NativeCleanupPlan unwind;
    unsigned tryBlockCount = 0;
    const void* tryBlocks = nullptr;
    unsigned ipMapCount = 0;
    const void* ipMap = nullptr;
};
static_assert(offsetof(HashGuardMetadata, unwind) == 0x00);
static_assert(offsetof(HashGuardMetadata, tryBlockCount) == 0x0c);
static_assert(offsetof(HashGuardMetadata, tryBlocks) == 0x10);
static_assert(offsetof(HashGuardMetadata, ipMapCount) == 0x14);
static_assert(offsetof(HashGuardMetadata, ipMap) == 0x18);
static_assert(sizeof(HashGuardMetadata) == 0x1c);

constexpr platform::NativeCleanupStep kWorldBodyHashGuardSteps[] = {{-1, nfs_code_8919120}};
[[gnu::used]] constinit const HashGuardMetadata kWorldBodyHashGuardInfo
    __asm__("nfs_net_WorldBodyHashGuardInfo") = {
        platform::NativeCleanupPlan(kWorldBodyHashGuardSteps),
    };

constexpr platform::NativeCleanupStep kBodyServiceHashGuardSteps[] = {{-1, nfs_code_8919152}};
[[gnu::used]] constinit const HashGuardMetadata kBodyServiceHashGuardInfo
    __asm__("nfs_net_BodyServiceHashGuardInfo") = {
        platform::NativeCleanupPlan(kBodyServiceHashGuardSteps),
    };

constexpr platform::NativeCleanupStep kWorldEffectHashGuardSteps[] = {{-1, nfs_code_8919184}};
[[gnu::used]] constinit const HashGuardMetadata kWorldEffectHashGuardInfo
    __asm__("nfs_net_WorldEffectHashGuardInfo") = {
        platform::NativeCleanupPlan(kWorldEffectHashGuardSteps),
    };

constexpr platform::NativeCleanupStep kEffectServiceHashGuardSteps[] = {{-1, nfs_code_8919216}};
[[gnu::used]] constinit const HashGuardMetadata kEffectServiceHashGuardInfo
    __asm__("nfs_net_EffectServiceHashGuardInfo") = {
        platform::NativeCleanupPlan(kEffectServiceHashGuardSteps),
    };

}  // namespace

// Native byte guard, FS frame and exact family-specific return transport.
// Linked EH data/dispatch, fault and caller/publication proofs remain required.
#define NFS_NATIVE_HASH_OUT(GUARD, CACHE, TEXT, ACTION, HANDLER, INFO) \
asm volatile( \
".intel_syntax noprefix\n\t" \
".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t" \
".byte 0x8a,0x0d\n\t" \
".long " GUARD "\n\t" \
".byte 0x6a,0xff\n\t" \
".byte 0x68\n\t" \
".long " NFS_ASM_CODE(HANDLER) "\n\t" \
".byte 0x50\n\t" \
".byte 0xb8,0x01,0x00,0x00,0x00\n\t" \
".byte 0x84,0xc8\n\t" \
".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t" \
"jne .L_native_kind_warm_%=\n\t" \
".byte 0x09,0x05\n\t" \
".long " GUARD "\n\t" \
".byte 0x68\n\t" \
".long " TEXT "\n\t" \
".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t" \
"call " NFS_ASM_CODE(6079040) "\n\t" \
".byte 0x8b,0x4c,0x24,0x14\n\t" \
".byte 0xa3\n\t" \
".long " CACHE "\n\t" \
".byte 0x89,0x01\n\t" \
".byte 0x83,0xc4,0x04\n\t" \
".byte 0x8b,0xc1\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc2,0x04,0x00\n\t" \
".L_native_kind_warm_%=:\n\t" \
".byte 0x8b,0x0d\n\t" \
".long " CACHE "\n\t" \
".byte 0x8b,0x44,0x24,0x10\n\t" \
".byte 0x89,0x08\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc2,0x04,0x00\n\t" \
NFS_ASM_ENTRY(ACTION) \
".byte 0xa1\n\t" \
".long " GUARD "\n\t" \
".byte 0x83,0xe0,0xfe\n\t" \
".byte 0xa3\n\t" \
".long " GUARD "\n\t" \
".byte 0xc3\n\t" \
NFS_ASM_ENTRY(HANDLER) \
".byte 0xb8\n\t" \
".long " INFO "\n\t" \
"jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t" \
".att_syntax prefix" \
: \
: \
: "eax", "ecx", "edx", "cc", "memory"); \
__builtin_unreachable();

#define NFS_NATIVE_HASH_VALUE(GUARD, CACHE, TEXT, ACTION, HANDLER, INFO) \
asm volatile( \
".intel_syntax noprefix\n\t" \
".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t" \
".byte 0x8a,0x0d\n\t" \
".long " GUARD "\n\t" \
".byte 0x6a,0xff\n\t" \
".byte 0x68\n\t" \
".long " NFS_ASM_CODE(HANDLER) "\n\t" \
".byte 0x50\n\t" \
".byte 0xb8,0x01,0x00,0x00,0x00\n\t" \
".byte 0x84,0xc8\n\t" \
".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t" \
"jne .L_native_kind_warm_%=\n\t" \
".byte 0x09,0x05\n\t" \
".long " GUARD "\n\t" \
".byte 0x68\n\t" \
".long " TEXT "\n\t" \
".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t" \
"call " NFS_ASM_CODE(6079040) "\n\t" \
".byte 0x83,0xc4,0x04\n\t" \
".byte 0xa3\n\t" \
".long " CACHE "\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc3\n\t" \
".L_native_kind_warm_%=:\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0xa1\n\t" \
".long " CACHE "\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc3\n\t" \
NFS_ASM_ENTRY(ACTION) \
".byte 0xa1\n\t" \
".long " GUARD "\n\t" \
".byte 0x83,0xe0,0xfe\n\t" \
".byte 0xa3\n\t" \
".long " GUARD "\n\t" \
".byte 0xc3\n\t" \
NFS_ASM_ENTRY(HANDLER) \
".byte 0xb8\n\t" \
".long " INFO "\n\t" \
"jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t" \
".att_syntax prefix" \
: \
: \
: "eax", "ecx", "edx", "cc", "memory"); \
__builtin_unreachable();


// The connection names. Hidden return pointer, popped by the callee.
// 0x004AE550  "CarSoundConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_CarSoundConn_4ae550([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00913BFC, +0x0, 0x00913bfc), NFS_ASM_AT(bss_00913BF8, +0x0, 0x00913bf8), NFS_ASM_AT(rdata_00896840, +0x0, 0x00896840), 8827376, 8827390, NFS_ASM_AT(rdata_008CD094, +0x0, 0x008cd094));
}

// 0x004AE6D0  "HeliSoundConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_HeliSoundConn_4ae6d0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00913C0C, +0x0, 0x00913c0c), NFS_ASM_AT(bss_00913C08, +0x0, 0x00913c08), NFS_ASM_AT(rdata_00896878, +0x0, 0x00896878), 8827472, 8827486, NFS_ASM_AT(rdata_008CD100, +0x0, 0x008cd100));
}

// 0x00620340  "World_UpdateBody"
__attribute__((naked)) unsigned* NFS_STDCALL Id_World_UpdateBody_620340([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00920470, +0x0, 0x00920470), NFS_ASM_AT(bss_0092046C, +0x0, 0x0092046c), NFS_ASM_AT(rdata_008A6750, +0x0, 0x008a6750), 8874848, 8874862, NFS_ASM_AT(rdata_008D992C, +0x0, 0x008d992c));
}

// 0x00668B30  "WorldBodyConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_WorldBodyConn_668b30([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_0092C6D0, +0x0, 0x0092c6d0), NFS_ASM_AT(bss_0092C6CC, +0x0, 0x0092c6cc), NFS_ASM_AT(rdata_008A9490, +0x0, 0x008a9490), 8889680, 8889694, NFS_ASM_AT(rdata_008DDA08, +0x0, 0x008dda08));
}

// 0x0066AC90  "SmackableRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_SmackableRenderConn_66ac90([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_0092C6E8, +0x0, 0x0092c6e8), NFS_ASM_AT(bss_0092C6E4, +0x0, 0x0092c6e4), NFS_ASM_AT(rdata_008A94D0, +0x0, 0x008a94d0), 8889904, 8889918, NFS_ASM_AT(rdata_008DDB0C, +0x0, 0x008ddb0c));
}

// 0x0068C360  "CarRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_CarRenderConn_68c360([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00938648, +0x0, 0x00938648), NFS_ASM_AT(bss_00938644, +0x0, 0x00938644), NFS_ASM_AT(rdata_008AB128, +0x0, 0x008ab128), 8895984, 8895998, NFS_ASM_AT(rdata_008DF344, +0x0, 0x008df344));
}

// 0x0068C6F0  "HeliRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_HeliRenderConn_68c6f0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00938658, +0x0, 0x00938658), NFS_ASM_AT(bss_00938654, +0x0, 0x00938654), NFS_ASM_AT(rdata_008AB160, +0x0, 0x008ab160), 8896080, 8896094, NFS_ASM_AT(rdata_008DF3B0, +0x0, 0x008df3b0));
}

// 0x0068C880  "VehicleFragmentConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_VehicleFragmentConn_68c880([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00938668, +0x0, 0x00938668), NFS_ASM_AT(bss_00938664, +0x0, 0x00938664), NFS_ASM_AT(rdata_008AB198, +0x0, 0x008ab198), 8896144, 8896158, NFS_ASM_AT(rdata_008DF3F8, +0x0, 0x008df3f8));
}

// 0x00693BE0  "CarSoundConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_CarSoundConn_693be0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00938680, +0x0, 0x00938680), NFS_ASM_AT(bss_0093867C, +0x0, 0x0093867c), NFS_ASM_AT(rdata_00896840, +0x0, 0x00896840), 8896368, 8896382, NFS_ASM_AT(rdata_008DF504, +0x0, 0x008df504));
}

// 0x00693F60  "HeliSoundConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_HeliSoundConn_693f60([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00938690, +0x0, 0x00938690), NFS_ASM_AT(bss_0093868C, +0x0, 0x0093868c), NFS_ASM_AT(rdata_00896878, +0x0, 0x00896878), 8896464, 8896478, NFS_ASM_AT(rdata_008DF570, +0x0, 0x008df570));
}

// 0x006E85F0  "World_OneShotEffect"
__attribute__((naked)) unsigned* NFS_STDCALL Id_World_OneShotEffect_6e85f0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00988ED8, +0x0, 0x00988ed8), NFS_ASM_AT(bss_00988ED4, +0x0, 0x00988ed4), NFS_ASM_AT(rdata_008B0418, +0x0, 0x008b0418), 8906560, 8906574, NFS_ASM_AT(rdata_008E1C18, +0x0, 0x008e1c18));
}

// 0x006E8740  "WorldEffectConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_WorldEffectConn_6e8740([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_00988EE8, +0x0, 0x00988ee8), NFS_ASM_AT(bss_00988EE4, +0x0, 0x00988ee4), NFS_ASM_AT(rdata_008B0454, +0x0, 0x008b0454), 8906624, 8906638, NFS_ASM_AT(rdata_008E1C60, +0x0, 0x008e1c60));
}

// 0x007365F0  "HeliRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_HeliRenderConn_7365f0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B36E8, +0x0, 0x009b36e8), NFS_ASM_AT(bss_009B36E4, +0x0, 0x009b36e4), NFS_ASM_AT(rdata_008AB160, +0x0, 0x008ab160), 8915104, 8915118, NFS_ASM_AT(rdata_008E4364, +0x0, 0x008e4364));
}

// 0x00736730  "VehicleFragmentConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_VehicleFragmentConn_736730([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B36F8, +0x0, 0x009b36f8), NFS_ASM_AT(bss_009B36F4, +0x0, 0x009b36f4), NFS_ASM_AT(rdata_008AB198, +0x0, 0x008ab198), 8915168, 8915182, NFS_ASM_AT(rdata_008E43AC, +0x0, 0x008e43ac));
}

// 0x00736870  "SmackableRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_SmackableRenderConn_736870([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B3708, +0x0, 0x009b3708), NFS_ASM_AT(bss_009B3704, +0x0, 0x009b3704), NFS_ASM_AT(rdata_008A94D0, +0x0, 0x008a94d0), 8915232, 8915246, NFS_ASM_AT(rdata_008E43F4, +0x0, 0x008e43f4));
}

// 0x00741FE0  "CarRenderConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_CarRenderConn_741fe0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B3774, +0x0, 0x009b3774), NFS_ASM_AT(bss_009B3770, +0x0, 0x009b3770), NFS_ASM_AT(rdata_008AB128, +0x0, 0x008ab128), 8915728, 8915742, NFS_ASM_AT(rdata_008E459C, +0x0, 0x008e459c));
}

// 0x007682E0  "WorldBodyConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_WorldBodyConn_7682e0([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B3A78, +0x0, 0x009b3a78), NFS_ASM_AT(bss_009B3A74, +0x0, 0x009b3a74), NFS_ASM_AT(rdata_008A9490, +0x0, 0x008a9490), 8919120, 8919134, NFS_ASM_AT(nfs_net_WorldBodyHashGuardInfo, +0x0, 0x008e5410));
}

// 0x00768450  "WorldEffectConn"
__attribute__((naked)) unsigned* NFS_STDCALL Id_WorldEffectConn_768450([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_OUT(NFS_ASM_AT(bss_009B3A88, +0x0, 0x009b3a88), NFS_ASM_AT(bss_009B3A84, +0x0, 0x009b3a84), NFS_ASM_AT(rdata_008B0454, +0x0, 0x008b0454), 8919184, 8919198, NFS_ASM_AT(nfs_net_WorldEffectHashGuardInfo, +0x0, 0x008e5458));
}

// The packet names. The hash comes back in eax.
// 0x004AE5F0  "Pkt_Car_Service"
__attribute__((naked)) unsigned Id_Pkt_Car_Service_4ae5f0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00913C04, +0x0, 0x00913c04), NFS_ASM_AT(bss_00913C00, +0x0, 0x00913c00), NFS_ASM_AT(rdata_00896850, +0x0, 0x00896850), 8827408, 8827422, NFS_ASM_AT(rdata_008CD0B8, +0x0, 0x008cd0b8));
}

// 0x004AE770  "Pkt_Heli_Service"
__attribute__((naked)) unsigned Id_Pkt_Heli_Service_4ae770() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00913C14, +0x0, 0x00913c14), NFS_ASM_AT(bss_00913C10, +0x0, 0x00913c10), NFS_ASM_AT(rdata_00896888, +0x0, 0x00896888), 8827504, 8827518, NFS_ASM_AT(rdata_008CD124, +0x0, 0x008cd124));
}

// 0x006203E0  "Pkt_Body_Send"
__attribute__((naked)) unsigned Id_Pkt_Body_Send_6203e0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00920478, +0x0, 0x00920478), NFS_ASM_AT(bss_00920474, +0x0, 0x00920474), NFS_ASM_AT(rdata_008A6764, +0x0, 0x008a6764), 8874880, 8874894, NFS_ASM_AT(rdata_008D9950, +0x0, 0x008d9950));
}

// 0x00668BD0  "Pkt_Body_Open"
__attribute__((naked)) unsigned Id_Pkt_Body_Open_668bd0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_0092C6D8, +0x0, 0x0092c6d8), NFS_ASM_AT(bss_0092C6D4, +0x0, 0x0092c6d4), NFS_ASM_AT(bodyOpenPacketName, +0x0, 0x008a94a0), 8889712, 8889726, NFS_ASM_AT(rdata_008DDA2C, +0x0, 0x008dda2c));
}

// 0x0066AD30  "Pkt_Smackable_Open"
__attribute__((naked)) unsigned Id_Pkt_Smackable_Open_66ad30() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_0092C6F0, +0x0, 0x0092c6f0), NFS_ASM_AT(bss_0092C6EC, +0x0, 0x0092c6ec), NFS_ASM_AT(rdata_008A94E4, +0x0, 0x008a94e4), 8889936, 8889950, NFS_ASM_AT(rdata_008DDB30, +0x0, 0x008ddb30));
}

// 0x0068C400  "Pkt_Car_Open"
__attribute__((naked)) unsigned Id_Pkt_Car_Open_68c400() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00938650, +0x0, 0x00938650), NFS_ASM_AT(bss_0093864C, +0x0, 0x0093864c), NFS_ASM_AT(rdata_008AB138, +0x0, 0x008ab138), 8896016, 8896030, NFS_ASM_AT(rdata_008DF368, +0x0, 0x008df368));
}

// 0x0068C790  "Pkt_Heli_Open"
__attribute__((naked)) unsigned Id_Pkt_Heli_Open_68c790() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00938660, +0x0, 0x00938660), NFS_ASM_AT(bss_0093865C, +0x0, 0x0093865c), NFS_ASM_AT(rdata_008AB170, +0x0, 0x008ab170), 8896112, 8896126, NFS_ASM_AT(rdata_008DF3D4, +0x0, 0x008df3d4));
}

// 0x0068C920  "Pkt_VehicleFragment_Open"
__attribute__((naked)) unsigned Id_Pkt_VehicleFragment_Open_68c920() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(vehicleFragmentKeyStorage, +0x0, 0x00938670), NFS_ASM_AT(bss_0093866C, +0x0, 0x0093866c), NFS_ASM_AT(rdata_008AB1AC, +0x0, 0x008ab1ac), 8896176, 8896190, NFS_ASM_AT(rdata_008DF41C, +0x0, 0x008df41c));
}

// 0x00693C80  "Pkt_Car_Open"
__attribute__((naked)) unsigned Id_Pkt_Car_Open_693c80() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00938688, +0x0, 0x00938688), NFS_ASM_AT(bss_00938684, +0x0, 0x00938684), NFS_ASM_AT(rdata_008AB138, +0x0, 0x008ab138), 8896400, 8896414, NFS_ASM_AT(rdata_008DF528, +0x0, 0x008df528));
}

// 0x00694000  "Pkt_Heli_Open"
__attribute__((naked)) unsigned Id_Pkt_Heli_Open_694000() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00938698, +0x0, 0x00938698), NFS_ASM_AT(bss_00938694, +0x0, 0x00938694), NFS_ASM_AT(rdata_008AB170, +0x0, 0x008ab170), 8896496, 8896510, NFS_ASM_AT(rdata_008DF594, +0x0, 0x008df594));
}

// 0x006E8690  "Pkt_Effect_Send"
__attribute__((naked)) unsigned Id_Pkt_Effect_Send_6e8690() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00988EE0, +0x0, 0x00988ee0), NFS_ASM_AT(bss_00988EDC, +0x0, 0x00988edc), NFS_ASM_AT(rdata_008B042C, +0x0, 0x008b042c), 8906592, 8906606, NFS_ASM_AT(rdata_008E1C3C, +0x0, 0x008e1c3c));
}

// 0x006E87E0  "Pkt_Effect_Open"
__attribute__((naked)) unsigned Id_Pkt_Effect_Open_6e87e0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_00988EF0, +0x0, 0x00988ef0), NFS_ASM_AT(bss_00988EEC, +0x0, 0x00988eec), NFS_ASM_AT(rdata_008B0464, +0x0, 0x008b0464), 8906656, 8906670, NFS_ASM_AT(rdata_008E1C84, +0x0, 0x008e1c84));
}

// 0x00736690  "Pkt_Heli_Service"
__attribute__((naked)) unsigned Id_Pkt_Heli_Service_736690() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B36F0, +0x0, 0x009b36f0), NFS_ASM_AT(bss_009B36EC, +0x0, 0x009b36ec), NFS_ASM_AT(rdata_00896888, +0x0, 0x00896888), 8915136, 8915150, NFS_ASM_AT(rdata_008E4388, +0x0, 0x008e4388));
}

// 0x007367D0  "Pkt_VehicleFragment_Service"
__attribute__((naked)) unsigned Id_Pkt_VehicleFragment_Service_7367d0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B3700, +0x0, 0x009b3700), NFS_ASM_AT(bss_009B36FC, +0x0, 0x009b36fc), NFS_ASM_AT(rdata_008B47F0, +0x0, 0x008b47f0), 8915200, 8915214, NFS_ASM_AT(rdata_008E43D0, +0x0, 0x008e43d0));
}

// 0x00736910  "Pkt_Smackable_Service"
__attribute__((naked)) unsigned Id_Pkt_Smackable_Service_736910() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B3710, +0x0, 0x009b3710), NFS_ASM_AT(bss_009B370C, +0x0, 0x009b370c), NFS_ASM_AT(rdata_008B4824, +0x0, 0x008b4824), 8915264, 8915278, NFS_ASM_AT(rdata_008E4418, +0x0, 0x008e4418));
}

// 0x00742080  "Pkt_Car_Service"
__attribute__((naked)) unsigned Id_Pkt_Car_Service_742080() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B377C, +0x0, 0x009b377c), NFS_ASM_AT(bss_009B3778, +0x0, 0x009b3778), NFS_ASM_AT(rdata_00896850, +0x0, 0x00896850), 8915760, 8915774, NFS_ASM_AT(rdata_008E45C0, +0x0, 0x008e45c0));
}

// 0x00768380  "Pkt_Body_Service"
__attribute__((naked)) unsigned Id_Pkt_Body_Service_768380() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B3A80, +0x0, 0x009b3a80), NFS_ASM_AT(bss_009B3A7C, +0x0, 0x009b3a7c), NFS_ASM_AT(rdata_008B5B4C, +0x0, 0x008b5b4c), 8919152, 8919166, NFS_ASM_AT(nfs_net_BodyServiceHashGuardInfo, +0x0, 0x008e5434));
}

// 0x007684F0  "Pkt_Effect_Service"
__attribute__((naked)) unsigned Id_Pkt_Effect_Service_7684f0() {
    NFS_NATIVE_HASH_VALUE(NFS_ASM_AT(bss_009B3A90, +0x0, 0x009b3a90), NFS_ASM_AT(bss_009B3A8C, +0x0, 0x009b3a8c), NFS_ASM_AT(rdata_008B5B78, +0x0, 0x008b5b78), 8919216, 8919230, NFS_ASM_AT(nfs_net_EffectServiceHashGuardInfo, +0x0, 0x008e547c));
}

#undef NFS_NATIVE_HASH_OUT
#undef NFS_NATIVE_HASH_VALUE

// Slot 4 of each copied packet descriptor returns its byte count in EAX.
// The two versions of each Open descriptor retain independent packet
// layouts even where their network kind hashes share the same name.
__attribute__((noipa, no_icf)) unsigned CarSoundServicePacketSize() { return 0xfcu; }
__attribute__((noipa, no_icf)) unsigned HelicopterSoundServicePacketSize() { return 0xcu; }
__attribute__((noipa, no_icf)) unsigned WorldBodyUpdatePacketSize() { return 0x48u; }
__attribute__((noipa, no_icf)) unsigned WorldBodyOpenPacketSize() { return 0x48u; }
__attribute__((noipa, no_icf)) unsigned SmackableOpenPacketSize() { return 0x18u; }
__attribute__((noipa, no_icf)) unsigned CarRenderOpenPacketSize() { return 0x1cu; }
__attribute__((noipa, no_icf)) unsigned HelicopterRenderOpenPacketSize() { return 0x10u; }
__attribute__((noipa, no_icf)) unsigned VehicleFragmentOpenPacketSize() { return 0x14u; }
__attribute__((noipa, no_icf)) unsigned CarSoundOpenPacketSize() { return 0x18u; }
__attribute__((noipa, no_icf)) unsigned HelicopterSoundOpenPacketSize() { return 0xcu; }
__attribute__((noipa, no_icf)) unsigned WorldEffectSendPacketSize() { return 0x30u; }
__attribute__((noipa, no_icf)) unsigned WorldEffectOpenPacketSize() { return 0x18u; }

}  // namespace nfs::net

NFS_BIND_CODE(0x004ae5d0, nfs::net::CarSoundServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x004ae5d0, nfs::net::CarSoundServicePacketSize);
NFS_BIND_CODE(0x004ae750, nfs::net::HelicopterSoundServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x004ae750, nfs::net::HelicopterSoundServicePacketSize);
NFS_BIND_CODE(0x006203c0, nfs::net::WorldBodyUpdatePacketSize);
NFS_DIAGNOSTIC_CODE(0x006203c0, nfs::net::WorldBodyUpdatePacketSize);
NFS_BIND_CODE(0x00668bb0, nfs::net::WorldBodyOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x00668bb0, nfs::net::WorldBodyOpenPacketSize);
NFS_BIND_CODE(0x0066ad10, nfs::net::SmackableOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x0066ad10, nfs::net::SmackableOpenPacketSize);
NFS_BIND_CODE(0x0068c3e0, nfs::net::CarRenderOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x0068c3e0, nfs::net::CarRenderOpenPacketSize);
NFS_BIND_CODE(0x0068c770, nfs::net::HelicopterRenderOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x0068c770, nfs::net::HelicopterRenderOpenPacketSize);
NFS_BIND_CODE(0x0068c900, nfs::net::VehicleFragmentOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x0068c900, nfs::net::VehicleFragmentOpenPacketSize);
NFS_BIND_CODE(0x00693c60, nfs::net::CarSoundOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x00693c60, nfs::net::CarSoundOpenPacketSize);
NFS_BIND_CODE(0x00693fe0, nfs::net::HelicopterSoundOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x00693fe0, nfs::net::HelicopterSoundOpenPacketSize);
NFS_BIND_CODE(0x006e8670, nfs::net::WorldEffectSendPacketSize);
NFS_DIAGNOSTIC_CODE(0x006e8670, nfs::net::WorldEffectSendPacketSize);
NFS_BIND_CODE(0x006e87c0, nfs::net::WorldEffectOpenPacketSize);
NFS_DIAGNOSTIC_CODE(0x006e87c0, nfs::net::WorldEffectOpenPacketSize);

NFS_BIND_CODE(0x004ae550, nfs::net::Id_CarSoundConn_4ae550);
NFS_DIAGNOSTIC_CODE(0x004ae550, nfs::net::Id_CarSoundConn_4ae550);
NFS_BIND_CODE(0x004ae6d0, nfs::net::Id_HeliSoundConn_4ae6d0);
NFS_DIAGNOSTIC_CODE(0x004ae6d0, nfs::net::Id_HeliSoundConn_4ae6d0);
NFS_BIND_CODE(0x00620340, nfs::net::Id_World_UpdateBody_620340);
NFS_DIAGNOSTIC_CODE(0x00620340, nfs::net::Id_World_UpdateBody_620340);
NFS_BIND_CODE(0x00668b30, nfs::net::Id_WorldBodyConn_668b30);
NFS_DIAGNOSTIC_CODE(0x00668b30, nfs::net::Id_WorldBodyConn_668b30);
NFS_BIND_CODE(0x0066ac90, nfs::net::Id_SmackableRenderConn_66ac90);
NFS_DIAGNOSTIC_CODE(0x0066ac90, nfs::net::Id_SmackableRenderConn_66ac90);
NFS_BIND_CODE(0x0068c360, nfs::net::Id_CarRenderConn_68c360);
NFS_DIAGNOSTIC_CODE(0x0068c360, nfs::net::Id_CarRenderConn_68c360);
NFS_BIND_CODE(0x0068c6f0, nfs::net::Id_HeliRenderConn_68c6f0);
NFS_DIAGNOSTIC_CODE(0x0068c6f0, nfs::net::Id_HeliRenderConn_68c6f0);
NFS_BIND_CODE(0x0068c880, nfs::net::Id_VehicleFragmentConn_68c880);
NFS_DIAGNOSTIC_CODE(0x0068c880, nfs::net::Id_VehicleFragmentConn_68c880);
NFS_BIND_CODE(0x00693be0, nfs::net::Id_CarSoundConn_693be0);
NFS_DIAGNOSTIC_CODE(0x00693be0, nfs::net::Id_CarSoundConn_693be0);
NFS_BIND_CODE(0x00693f60, nfs::net::Id_HeliSoundConn_693f60);
NFS_DIAGNOSTIC_CODE(0x00693f60, nfs::net::Id_HeliSoundConn_693f60);
NFS_BIND_CODE(0x006e85f0, nfs::net::Id_World_OneShotEffect_6e85f0);
NFS_DIAGNOSTIC_CODE(0x006e85f0, nfs::net::Id_World_OneShotEffect_6e85f0);
NFS_BIND_CODE(0x006e8740, nfs::net::Id_WorldEffectConn_6e8740);
NFS_DIAGNOSTIC_CODE(0x006e8740, nfs::net::Id_WorldEffectConn_6e8740);
NFS_BIND_CODE(0x007365f0, nfs::net::Id_HeliRenderConn_7365f0);
NFS_DIAGNOSTIC_CODE(0x007365f0, nfs::net::Id_HeliRenderConn_7365f0);
NFS_BIND_CODE(0x00736730, nfs::net::Id_VehicleFragmentConn_736730);
NFS_DIAGNOSTIC_CODE(0x00736730, nfs::net::Id_VehicleFragmentConn_736730);
NFS_BIND_CODE(0x00736870, nfs::net::Id_SmackableRenderConn_736870);
NFS_DIAGNOSTIC_CODE(0x00736870, nfs::net::Id_SmackableRenderConn_736870);
NFS_BIND_CODE(0x00741fe0, nfs::net::Id_CarRenderConn_741fe0);
NFS_DIAGNOSTIC_CODE(0x00741fe0, nfs::net::Id_CarRenderConn_741fe0);
NFS_BIND_CODE(0x007682e0, nfs::net::Id_WorldBodyConn_7682e0);
NFS_DIAGNOSTIC_CODE(0x007682e0, nfs::net::Id_WorldBodyConn_7682e0);
NFS_BIND_CODE(0x00768450, nfs::net::Id_WorldEffectConn_768450);
NFS_DIAGNOSTIC_CODE(0x00768450, nfs::net::Id_WorldEffectConn_768450);
NFS_BIND_CODE(0x004ae5f0, nfs::net::Id_Pkt_Car_Service_4ae5f0);
NFS_DIAGNOSTIC_CODE(0x004ae5f0, nfs::net::Id_Pkt_Car_Service_4ae5f0);
NFS_BIND_CODE(0x004ae770, nfs::net::Id_Pkt_Heli_Service_4ae770);
NFS_DIAGNOSTIC_CODE(0x004ae770, nfs::net::Id_Pkt_Heli_Service_4ae770);
NFS_BIND_CODE(0x006203e0, nfs::net::Id_Pkt_Body_Send_6203e0);
NFS_DIAGNOSTIC_CODE(0x006203e0, nfs::net::Id_Pkt_Body_Send_6203e0);
NFS_BIND_CODE(0x00668bd0, nfs::net::Id_Pkt_Body_Open_668bd0);
NFS_DIAGNOSTIC_CODE(0x00668bd0, nfs::net::Id_Pkt_Body_Open_668bd0);
NFS_BIND_CODE(0x0066ad30, nfs::net::Id_Pkt_Smackable_Open_66ad30);
NFS_DIAGNOSTIC_CODE(0x0066ad30, nfs::net::Id_Pkt_Smackable_Open_66ad30);
NFS_BIND_CODE(0x0068c400, nfs::net::Id_Pkt_Car_Open_68c400);
NFS_DIAGNOSTIC_CODE(0x0068c400, nfs::net::Id_Pkt_Car_Open_68c400);
NFS_BIND_CODE(0x0068c790, nfs::net::Id_Pkt_Heli_Open_68c790);
NFS_DIAGNOSTIC_CODE(0x0068c790, nfs::net::Id_Pkt_Heli_Open_68c790);
NFS_BIND_CODE(0x0068c920, nfs::net::Id_Pkt_VehicleFragment_Open_68c920);
NFS_DIAGNOSTIC_CODE(0x0068c920, nfs::net::Id_Pkt_VehicleFragment_Open_68c920);
NFS_BIND_CODE(0x00693c80, nfs::net::Id_Pkt_Car_Open_693c80);
NFS_DIAGNOSTIC_CODE(0x00693c80, nfs::net::Id_Pkt_Car_Open_693c80);
NFS_BIND_CODE(0x00694000, nfs::net::Id_Pkt_Heli_Open_694000);
NFS_DIAGNOSTIC_CODE(0x00694000, nfs::net::Id_Pkt_Heli_Open_694000);
NFS_BIND_CODE(0x006e8690, nfs::net::Id_Pkt_Effect_Send_6e8690);
NFS_DIAGNOSTIC_CODE(0x006e8690, nfs::net::Id_Pkt_Effect_Send_6e8690);
NFS_BIND_CODE(0x006e87e0, nfs::net::Id_Pkt_Effect_Open_6e87e0);
NFS_DIAGNOSTIC_CODE(0x006e87e0, nfs::net::Id_Pkt_Effect_Open_6e87e0);
NFS_BIND_CODE(0x00736690, nfs::net::Id_Pkt_Heli_Service_736690);
NFS_DIAGNOSTIC_CODE(0x00736690, nfs::net::Id_Pkt_Heli_Service_736690);
NFS_BIND_CODE(0x007367d0, nfs::net::Id_Pkt_VehicleFragment_Service_7367d0);
NFS_DIAGNOSTIC_CODE(0x007367d0, nfs::net::Id_Pkt_VehicleFragment_Service_7367d0);
NFS_BIND_CODE(0x00736910, nfs::net::Id_Pkt_Smackable_Service_736910);
NFS_DIAGNOSTIC_CODE(0x00736910, nfs::net::Id_Pkt_Smackable_Service_736910);
NFS_BIND_CODE(0x00742080, nfs::net::Id_Pkt_Car_Service_742080);
NFS_DIAGNOSTIC_CODE(0x00742080, nfs::net::Id_Pkt_Car_Service_742080);
NFS_BIND_CODE(0x00768380, nfs::net::Id_Pkt_Body_Service_768380);
NFS_DIAGNOSTIC_CODE(0x00768380, nfs::net::Id_Pkt_Body_Service_768380);
NFS_BIND_CODE(0x007684f0, nfs::net::Id_Pkt_Effect_Service_7684f0);
NFS_DIAGNOSTIC_CODE(0x007684f0, nfs::net::Id_Pkt_Effect_Service_7684f0);

// The packet vtables still reference these original jump entry addresses.
NFS_BIND_CODE(0x004ae5e0, nfs::net::Id_Pkt_Car_Service_4ae5f0);
NFS_DIAGNOSTIC_CODE(0x004ae5e0, nfs::net::Id_Pkt_Car_Service_4ae5f0);
NFS_BIND_CODE(0x004ae760, nfs::net::Id_Pkt_Heli_Service_4ae770);
NFS_DIAGNOSTIC_CODE(0x004ae760, nfs::net::Id_Pkt_Heli_Service_4ae770);
NFS_BIND_CODE(0x006203d0, nfs::net::Id_Pkt_Body_Send_6203e0);
NFS_DIAGNOSTIC_CODE(0x006203d0, nfs::net::Id_Pkt_Body_Send_6203e0);
NFS_BIND_CODE(0x00668bc0, nfs::net::Id_Pkt_Body_Open_668bd0);
NFS_DIAGNOSTIC_CODE(0x00668bc0, nfs::net::Id_Pkt_Body_Open_668bd0);
NFS_BIND_CODE(0x0066ad20, nfs::net::Id_Pkt_Smackable_Open_66ad30);
NFS_DIAGNOSTIC_CODE(0x0066ad20, nfs::net::Id_Pkt_Smackable_Open_66ad30);
NFS_BIND_CODE(0x0068c3f0, nfs::net::Id_Pkt_Car_Open_68c400);
NFS_DIAGNOSTIC_CODE(0x0068c3f0, nfs::net::Id_Pkt_Car_Open_68c400);
NFS_BIND_CODE(0x0068c780, nfs::net::Id_Pkt_Heli_Open_68c790);
NFS_DIAGNOSTIC_CODE(0x0068c780, nfs::net::Id_Pkt_Heli_Open_68c790);
NFS_BIND_CODE(0x0068c910, nfs::net::Id_Pkt_VehicleFragment_Open_68c920);
NFS_DIAGNOSTIC_CODE(0x0068c910, nfs::net::Id_Pkt_VehicleFragment_Open_68c920);
NFS_BIND_CODE(0x00693c70, nfs::net::Id_Pkt_Car_Open_693c80);
NFS_DIAGNOSTIC_CODE(0x00693c70, nfs::net::Id_Pkt_Car_Open_693c80);
NFS_BIND_CODE(0x00693ff0, nfs::net::Id_Pkt_Heli_Open_694000);
NFS_DIAGNOSTIC_CODE(0x00693ff0, nfs::net::Id_Pkt_Heli_Open_694000);
NFS_BIND_CODE(0x006e8680, nfs::net::Id_Pkt_Effect_Send_6e8690);
NFS_DIAGNOSTIC_CODE(0x006e8680, nfs::net::Id_Pkt_Effect_Send_6e8690);
NFS_BIND_CODE(0x006e87d0, nfs::net::Id_Pkt_Effect_Open_6e87e0);
NFS_DIAGNOSTIC_CODE(0x006e87d0, nfs::net::Id_Pkt_Effect_Open_6e87e0);
NFS_BIND_CODE(0x00736680, nfs::net::Id_Pkt_Heli_Service_736690);
NFS_DIAGNOSTIC_CODE(0x00736680, nfs::net::Id_Pkt_Heli_Service_736690);
NFS_BIND_CODE(0x007367c0, nfs::net::Id_Pkt_VehicleFragment_Service_7367d0);
NFS_DIAGNOSTIC_CODE(0x007367c0, nfs::net::Id_Pkt_VehicleFragment_Service_7367d0);
NFS_BIND_CODE(0x00736900, nfs::net::Id_Pkt_Smackable_Service_736910);
NFS_DIAGNOSTIC_CODE(0x00736900, nfs::net::Id_Pkt_Smackable_Service_736910);
NFS_BIND_CODE(0x00742070, nfs::net::Id_Pkt_Car_Service_742080);
NFS_DIAGNOSTIC_CODE(0x00742070, nfs::net::Id_Pkt_Car_Service_742080);
NFS_BIND_CODE(0x00768370, nfs::net::Id_Pkt_Body_Service_768380);
NFS_DIAGNOSTIC_CODE(0x00768370, nfs::net::Id_Pkt_Body_Service_768380);
NFS_BIND_CODE(0x007684e0, nfs::net::Id_Pkt_Effect_Service_7684f0);
NFS_DIAGNOSTIC_CODE(0x007684e0, nfs::net::Id_Pkt_Effect_Service_7684f0);
