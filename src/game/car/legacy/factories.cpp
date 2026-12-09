#include "game/memory/pools/fast_memory.h"
#include "game/car/suspension/suspensionracer.h"
#include "platform/debug_break.h"
#include "game/car/damage/damagedragster.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/memory/legacy/memory.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
extern unsigned char suspensionFactoryFrame[] __asm__("rdata_008E0CD0");
extern unsigned char dragsterFactoryFrame[] __asm__("rdata_008E1378");
}  // namespace nfs::car


// Seventeen factories that make one physics object out of one parameter
// record.
//
// The game keeps its vehicle parameters as records in an attribute-backed
// table, and each kind of behaviour -- suspension, engine, damage, rigid body
// -- is built from the record that names it. The factory is always the same
// three steps: check that the record really is of the type this factory
// expects, take a block of the right size out of gFastMem, and hand both the
// record and a scratch area to the constructor.
//
// The type check is diagnostic and not a guard. It compares the record's type
// key against one constant, then the record's name against the name the
// parameter class answers with, and on a mismatch it calls the retail assert
// stub at 0x0045CD20 -- two bytes, int3 and return, which stops under a
// debugger and does nothing without one. What happens after the mismatch is
// where the two families part, and it is reproduced rather than corrected:
//
//   * eleven of them never look at the record again, so a wrong type is only
//     reported;
//   * six of them read the record's parameter block immediately afterwards,
//     from a pointer the failed check has just set to null. That fault is the
//     original's, spelled out here as arithmetic on an address so that no
//     compiler is tempted to decide the branch above cannot happen and drop
//     the report with it.
//
// The two existing generic bodies retain every physical factory's native
// allocation cleanup frame, true slot and distinct action/handler/FuncInfo.
// The DamageRacer and DamageCopCar factories belong to named damage owners.
//
// The native bodies retain literal child call targets and the original
// stack-word transport. Full constructor contracts and deeper callback
// graphs remain separate from this factory-frame restoration.

namespace nfs::message {
// The four parameter classes whose name the type check compares against. All
// four are restored in message/ids.cpp -- they answer with a cached string
// object through a pointer the caller supplies.
unsigned* RBComplexParams_TypeName(unsigned* out);
unsigned* SuspensionParams_TypeName(unsigned* out);
unsigned* EngineParams_TypeName(unsigned* out);
unsigned* DamageParams_TypeName(unsigned* out);
}  // namespace nfs::message

namespace nfs::car {
namespace {

// The record: its name, the key of its type, and the parameter block.
constexpr unsigned kRecordName = 0x00u;
constexpr unsigned kRecordType = 0x04u;
constexpr unsigned kRecordParams = 0x08u;

// The one type key all seventeen compare against.
constexpr unsigned kParamsTypeKey = 0xa6b47facu;

// 0x0045CD20, not restored: int3 and return. The same stub memory/fastmem.cpp
// reaches for, and for the same reason -- it is the retail assert.
inline void Breakpoint() { ::nfs::platform::BreakIntoDebugger(); }

// The constructor: the object in ecx, the record's slot and a scratch area on
// the stack. It hands the object back, and the factory returns what it hands
// back.
using ConstructFn = void* NFS_THISCALL(void* self, void** slot, void* scratch);

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

// The parameter block the six copy onto the stack before building. Fifty-six
// bytes, of which the word at +0x0C is the one the copy skips -- the original
// leaves it as whatever was on the stack, and so does this.
struct Params {
    unsigned      f00, f04, f08, f0c, f10, f14, f18, f1c, f20, f24, f28;
    unsigned char f2c;
    unsigned char pad[3];
    unsigned      f30, f34;
};

// Report a record of the wrong type. Answers whether it was the right one.
template <class Traits>
bool RecordMatches(const void* record) {
    const void* name = nullptr;
    Traits::TypeName(&name);
    if (At<unsigned>(record, kRecordType) != kParamsTypeKey) {
        return false;
    }
    if (At<const void*>(record, kRecordName) != name) {
        Breakpoint();
        return false;
    }
    return true;
}

}  // namespace

// Native Build: each Traits instantiation keeps its distinct frame,
// action/handler/FuncInfo, true incoming slot and original scratch protocol.
template <class Traits>
void* Build([[maybe_unused]] void** slot) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr fs:[0]\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(%c[handler]) "\n\t"
        "push eax\n\t"
        "mov dword ptr fs:[0], esp\n\t"
        "sub esp, 0x10\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "mov edi, dword ptr [esp + 0x28]\n\t"
        "mov esi, dword ptr [edi]\n\t"
        "lea eax, [esp + 0x28]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(%c[type_name]) "\n\t"
        "mov eax, dword ptr [esi + 4]\n\t"
        "add esp, 4\n\t"
        "cmp eax, 0xa6b47fac\n\t"
        "jne .Lfactory_Build_21_%=\n\t"
        "mov esi, dword ptr [esi]\n\t"
        "cmp esi, dword ptr [esp + 0x28]\n\t"
        "je .Lfactory_Build_21_%=\n\t"
        NFS_ASM_BREAK_INTO_DEBUGGER
        ".Lfactory_Build_21_%=:\n\t"
        "push 0\n\t"
        "push %c[size]\n\t"
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        "call " NFS_ASM_CODE(6105552) "\n\t"
        "mov dword ptr [esp + 0x28], eax\n\t"
        "test eax, eax\n\t"
        "mov dword ptr [esp + 0x20], 0\n\t"
        "je .Lfactory_Build_40_%=\n\t"
        "lea ecx, [esp + 8]\n\t"
        "push ecx\n\t"
        "push edi\n\t"
        "mov ecx, eax\n\t"
        // Only the immediate Dragster constructor client gets this typed target.
        ".if %c[constructor] == 0x006b9c20\n\t"
        "call %P[dragster_constructor]\n\t"
        ".else\n\t"
        "call " NFS_ASM_CODE(%c[constructor]) "\n\t"
        ".endif\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov ecx, dword ptr [esp + 0x10]\n\t"
        "mov dword ptr fs:[0], ecx\n\t"
        "add esp, 0x1c\n\t"
        "ret\n\t"
        ".Lfactory_Build_40_%=:\n\t"
        "mov ecx, dword ptr [esp + 0x18]\n\t"
        "pop edi\n\t"
        ".byte 0x33,0xc0\n\t"  // Original exact XOR encoding.
        "pop esi\n\t"
        "mov dword ptr fs:[0], ecx\n\t"
        "add esp, 0x1c\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(%c[action])
        "push %c[size]\n\t"
        "mov eax, dword ptr [ebp + 4]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(6717872) "\n\t"
        "add esp, 8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(%c[handler])
        "mov eax,offset %c[info]\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(Traits::kNativeHandler),
          [action] "i"(Traits::kNativeAction),
          [info] "i"(Traits::kNativeInfo.Immediate()),
          [size] "i"(Traits::kSize),
          [type_name] "i"(Traits::kNativeTypeName),
          [constructor] "i"(Traits::kNativeConstructor),
          [breakpoint] "i"(&::nfs::platform::BreakIntoDebugger),
          [dragster_constructor] "i"(&DamageDragster::ConstructEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Native BuildFromParams: each Traits instantiation keeps its distinct frame,
// action/handler/FuncInfo, true incoming slot and original scratch protocol.
template <class Traits>
void* BuildFromParams([[maybe_unused]] void** slot) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr fs:[0]\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(%c[handler]) "\n\t"
        "push eax\n\t"
        "mov dword ptr fs:[0], esp\n\t"
        "sub esp, 0x38\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "mov edi, dword ptr [esp + 0x50]\n\t"
        "mov esi, dword ptr [edi]\n\t"
        "lea eax, [esp + 0x50]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(%c[type_name]) "\n\t"
        "mov eax, dword ptr [esi + 4]\n\t"
        "add esp, 4\n\t"
        "cmp eax, 0xa6b47fac\n\t"
        "jne .Lfactory_BuildFromParams_21_%=\n\t"
        "mov eax, dword ptr [esi]\n\t"
        "cmp eax, dword ptr [esp + 0x50]\n\t"
        "je .Lfactory_BuildFromParams_22_%=\n\t"
        NFS_ASM_BREAK_INTO_DEBUGGER
        ".Lfactory_BuildFromParams_21_%=:\n\t"
        ".byte 0x33,0xf6\n\t"  // Original exact XOR encoding.
        ".Lfactory_BuildFromParams_22_%=:\n\t"
        "mov eax, dword ptr [esi + 8]\n\t"
        "mov ecx, dword ptr [eax]\n\t"
        "mov edx, dword ptr [eax + 4]\n\t"
        "mov dword ptr [esp + 8], ecx\n\t"
        "mov ecx, dword ptr [eax + 8]\n\t"
        "mov dword ptr [esp + 0xc], edx\n\t"
        "mov edx, dword ptr [eax + 0x10]\n\t"
        "mov dword ptr [esp + 0x10], ecx\n\t"
        "mov ecx, dword ptr [eax + 0x14]\n\t"
        "mov dword ptr [esp + 0x18], edx\n\t"
        "mov edx, dword ptr [eax + 0x18]\n\t"
        "mov dword ptr [esp + 0x1c], ecx\n\t"
        "mov ecx, dword ptr [eax + 0x1c]\n\t"
        "mov dword ptr [esp + 0x20], edx\n\t"
        "mov edx, dword ptr [eax + 0x20]\n\t"
        "mov dword ptr [esp + 0x24], ecx\n\t"
        "mov ecx, dword ptr [eax + 0x24]\n\t"
        "mov dword ptr [esp + 0x28], edx\n\t"
        "mov edx, dword ptr [eax + 0x28]\n\t"
        "mov dword ptr [esp + 0x2c], ecx\n\t"
        "mov cl, byte ptr [eax + 0x2c]\n\t"
        "mov dword ptr [esp + 0x30], edx\n\t"
        "mov edx, dword ptr [eax + 0x30]\n\t"
        "mov eax, dword ptr [eax + 0x34]\n\t"
        "push 0\n\t"
        "mov byte ptr [esp + 0x38], cl\n\t"
        "push %c[size]\n\t"
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"
        "mov dword ptr [esp + 0x40], edx\n\t"
        "mov dword ptr [esp + 0x44], eax\n\t"
        "call " NFS_ASM_CODE(6105552) "\n\t"
        "mov dword ptr [esp + 0x50], eax\n\t"
        "test eax, eax\n\t"
        "mov dword ptr [esp + 0x48], 0\n\t"
        "je .Lfactory_BuildFromParams_68_%=\n\t"
        "lea ecx, [esp + 8]\n\t"
        "push ecx\n\t"
        "push edi\n\t"
        "mov ecx, eax\n\t"
        "call " NFS_ASM_CODE(%c[constructor]) "\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov ecx, dword ptr [esp + 0x38]\n\t"
        "mov dword ptr fs:[0], ecx\n\t"
        "add esp, 0x44\n\t"
        "ret\n\t"
        ".Lfactory_BuildFromParams_68_%=:\n\t"
        "mov ecx, dword ptr [esp + 0x40]\n\t"
        "pop edi\n\t"
        ".byte 0x33,0xc0\n\t"  // Original exact XOR encoding.
        "pop esi\n\t"
        "mov dword ptr fs:[0], ecx\n\t"
        "add esp, 0x44\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(%c[action])
        "push %c[size]\n\t"
        "mov eax, dword ptr [ebp + 4]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(6717872) "\n\t"
        "add esp, 8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(%c[handler])
        "mov eax,offset %c[info]\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(Traits::kNativeHandler),
          [action] "i"(Traits::kNativeAction),
          [info] "i"(Traits::kNativeInfo.Immediate()),
          [size] "i"(Traits::kSize),
          [type_name] "i"(Traits::kNativeTypeName),
          [constructor] "i"(Traits::kNativeConstructor),
          [breakpoint] "i"(&::nfs::platform::BreakIntoDebugger)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// One traits struct per factory. They live at namespace scope rather than in
// the unnamed namespace above, because they name the replacements through
// their template argument, and a name with internal linkage would leave those
// replacements invisible to `make abi`.

// 0x006B6A10
struct SuspensionRacer_Construct {
    static constexpr unsigned kNativeEntry = 0x6b6a10u;
    static constexpr unsigned kNativeAction = 0x87d8d0u;
    static constexpr unsigned kNativeHandler = 0x87d8e2u;
    static constexpr copy::Location<suspensionFactoryFrame, 0, 0x008e0cd0> kNativeInfo{};
    static constexpr unsigned kNativeTypeName = 0x668750u;
    static constexpr unsigned kNativeConstructor = 0x6b1bb0u;
    static constexpr unsigned kSize = 0x1c4u;
    static void TypeName(const void** result) {
        ::nfs::message::SuspensionParams_TypeName(reinterpret_cast<unsigned*>(result));
    }
    static void* Construct(void* self, void** slot, void* scratch) {
        return ::nfs::Named<ConstructFn>(&::nfs::car::SuspensionRacer::ConstructEntry)(self, slot, scratch);
    }
};

// 0x006BAE00
struct DamageDragster_Construct {
    static constexpr unsigned kNativeEntry = 0x6bae00u;
    static constexpr unsigned kNativeAction = 0x87e090u;
    static constexpr unsigned kNativeHandler = 0x87e0a2u;
    static constexpr copy::Location<dragsterFactoryFrame, 0, 0x008e1378> kNativeInfo{};
    static constexpr unsigned kNativeTypeName = 0x668850u;
    static constexpr unsigned kNativeConstructor = 0x6b9c20u;
    static constexpr unsigned kSize = 0xd8u;
    static void TypeName(const void** result) {
        ::nfs::message::DamageParams_TypeName(reinterpret_cast<unsigned*>(result));
    }
    static void* Construct(void* self, void** slot, void* scratch) {
        return DamageDragster::ConstructEntry(static_cast<DamageDragster*>(self), slot, scratch);
    }
};


}  // namespace nfs::car

NFS_BIND_CODE(0x006b6a10, nfs::car::Build<nfs::car::SuspensionRacer_Construct>);
NFS_DIAGNOSTIC_CODE(0x006b6a10, nfs::car::Build<nfs::car::SuspensionRacer_Construct>);
NFS_BIND_CODE(0x006bae00, nfs::car::Build<nfs::car::DamageDragster_Construct>);
NFS_DIAGNOSTIC_CODE(0x006bae00, nfs::car::Build<nfs::car::DamageDragster_Construct>);
