#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/camera/controllers/cameramover.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "game/memory/scalar_deleting_storage.h"

#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "game/world/collision/wcollider.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
// Existing cdecl4 Create endpoint and cdecl1 Release endpoint. Release's
// iterator aliases its actual incoming stack cell; keep that native entry.
void* Create_787580(unsigned key, void* second, void* third, void* fourth);
void WCollider_Destroy(void* collider);
}  // namespace nfs::world

namespace nfs::render {
unsigned NFS_THISCALL Unattach_5029b0(void* self, void* mover);
}  // namespace nfs::render

namespace nfs::camera {
namespace {

// Only the three raw words touched by the four base lifecycle operations.
struct __attribute__((may_alias)) TargetWords {
    unsigned char unknown00[0xbc];
    volatile unsigned unknownBC;
    volatile unsigned unknownC0;
    unsigned char unknownC4[0x1ec];
    volatile unsigned stateWord;
};
static_assert(offsetof(TargetWords, unknownBC) == 0xbc);
static_assert(offsetof(TargetWords, unknownC0) == 0xc0);
static_assert(offsetof(TargetWords, stateWord) == 0x2b0);

TargetWords* Words(void* target) { return static_cast<TargetWords*>(target); }

volatile unsigned& QuietWord() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(viewStatePublicationGate));
}

volatile unsigned& ActiveKindCount() {
    return ::nfs::SceneVisibilityOverrideCountVolatile();
}

}  // namespace

// 470894..4708B4: Create's four words precede the table publication;
// the WorldPos raw word is pending before the collider pointer is published.
// EBP remains the compiler's CFA base across both real provider calls.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CameraMover::InitializeResources() {
    asm volatile("pushl $0\n\t"
                 "pushl $0x1c\n\t"
                 "pushl $0\n\t"
                 "pushl $0\n\t"
                 "movl %[table],(%%esi)\n\t"
                 "call %c[create]\n\t"
                 "addl $16,%%esp\n\t"
                 "pushl $0x3ccccccd\n\t"
                 "movl %%eax,0x24(%%esi)\n\t"
                 "leal 0x28(%%esi),%%ecx\n\t"
                 "call %c[position]"
                 :
                 : "S"(this), [table] "i"(NFS_AT(cameraMoverDispatch)),
                   [create] "i"(&world::Create_787580),
                   [position] "i"(&world::Construct_449320)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

CameraMover* CameraMover::Construct(const volatile unsigned& actualRecord,
                                   const volatile unsigned& actualKind) {
    InitializeResources();
    const unsigned index = actualRecord;
    const unsigned initialKind = actualKind;
    recordIndex = index;
    active = 0;
    kind = initialKind;
    unknown64 = 0;
    static_cast<volatile unsigned&>(field_68) = 0;
    static_cast<volatile unsigned&>(field_6c) = 0;
    static_cast<volatile unsigned&>(field_78) = 0;
    static_cast<volatile unsigned&>(field_74) = 0;
    static_cast<volatile unsigned&>(field_70) = 0;

    if (index == 0xffffffffu) {
        view = nullptr;
        target = nullptr;
        savedTargetWord = 0;
    } else {
        auto* row = render::SceneViewRegistry::Get(index);
        asm volatile("" : "+r"(row));
        view = row;
        void* const initialTarget = row->camera;
        target = initialTarget;
        Words(initialTarget)->unknownC0 = 0x461c4000u;

        // Native 470908 reloads +1C after the C0 store. It holds that new
        // pointer through the guard and conditional 2B0 write below.
        void* const heldTarget = target;
        savedTargetWord = Words(heldTarget)->stateWord;
        if (active == 0) {
            active = 1;
            if (QuietWord() == 0) {
                const unsigned saved = savedTargetWord;
                Words(heldTarget)->stateWord = saved;
            }
            view->AttachCameraMover(this);
            // Attach may change +1C: this is a fresh target, not heldTarget.
            Words(target)->unknownBC = 0x3f000000u;
        }
    }

    const unsigned settledKind = kind;
    if (settledKind == 2 || settledKind == 6) {
        const unsigned count = ActiveKindCount();
        ActiveKindCount() = count + 1u;
    }
    return this;
}

void CameraMover::AcquireView() {
    if (active != 0) return;
    active = 1;
    if (QuietWord() == 0) {
        void* const heldTarget = target;
        const unsigned saved = savedTargetWord;
        Words(heldTarget)->stateWord = saved;
    }
    view->AttachCameraMover(this);
    Words(target)->unknownBC = 0x3f000000u;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CameraMover::ReleaseView() {
    if (active == 0) return;
    void* const heldTarget = target;
    active = 0;
    savedTargetWord = Words(heldTarget)->stateWord;
    // 46885A..46885E: the outgoing mover word precedes the fresh view read.
    asm volatile("pushl %%esi\n\t"
                 "movl 0x18(%%esi),%%ecx\n\t"
                 "call %c[detach]"
                 :
                 : "S"(this), [detach] "i"(&render::Unattach_5029b0)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// 470A13..470A1D: capture/push the collider before replacing the table.
// WCollider_Destroy must receive this actual pending argument cell.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CameraMover::ReleaseCollider() {
    unsigned settledKind;
    asm volatile("movl 0x24(%%esi),%%eax\n\t"
                 "pushl %%eax\n\t"
                 "movl %[table],(%%esi)\n\t"
                 "call %c[release]\n\t"
                 "movl 0xc(%%esi),%%eax\n\t"
                 "addl $4,%%esp"
                 : "=a"(settledKind)
                 : "S"(this), [table] "i"(NFS_AT(cameraMoverDispatch)),
                   [release] "i"(&world::WCollider_Destroy)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return settledKind;
}

// 470A4F..470A56: hold the view, then publish +20 with the mover word
// already pending. Leave_468840 has a different publication boundary.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CameraMover::StoreStateAndDetach(unsigned saved) {
    asm volatile("movl 0x18(%%esi),%%ecx\n\t"
                 "pushl %%esi\n\t"
                 "movl %%edi,0x20(%%esi)\n\t"
                 "call %c[detach]"
                 :
                 : "S"(this), "D"(saved),
                   [detach] "i"(&render::Unattach_5029b0)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void CameraMover::Destroy() {
    const unsigned settledKind = ReleaseCollider();
    if (settledKind == 2 || settledKind == 6) {
        const unsigned count = ActiveKindCount();
        ActiveKindCount() = count - 1u;
    }
    if (active != 0) {
        void* const heldTarget = target;
        active = 0;
        const unsigned saved = Words(heldTarget)->stateWord;
        StoreStateAndDetach(saved);
    }
}

void* __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL Construct_470890(void* self, unsigned recordIndex, unsigned kind) {
    const volatile unsigned* recordCell;
    const volatile unsigned* kindCell;
    asm volatile("leal %1,%0" : "=r"(recordCell) : "m"(recordIndex) : "memory");
    asm volatile("leal %1,%0" : "=r"(kindCell) : "m"(kind) : "memory");
    return static_cast<CameraMover*>(self)->Construct(*recordCell, *kindCell);
}

// Base CameraMover table slot 0 (0x00894BC8). The default writes AL
// without changing upper EAX or flags, and pops the three incoming words.
__attribute__((naked, noipa)) unsigned char NFS_THISCALL DefaultMoverReply(
    const CameraMover*, unsigned, unsigned, unsigned) {
    asm volatile("movb $1, %%al\n\tret $12" ::: "eax");
}

// Base CameraMover table +0x30. The native default clears only AX.
__attribute__((naked, noipa)) void NFS_THISCALL DefaultMoverWord(const CameraMover*) {
    asm volatile("xor %%ax, %%ax\n\tret" ::: "eax", "cc");
}

// Base table +0x10 returns a full zero word.
__attribute__((naked, noipa)) unsigned NFS_THISCALL DefaultMoverSlot4(const CameraMover*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

// Base table +0x2c reads the same default as the cubic mover override.
__attribute__((naked, noipa)) float NFS_THISCALL DefaultMoverWallClearance(const CameraMover*) {
    asm volatile("flds %0\n\tret" ::
        "m"(*reinterpret_cast<const volatile float*>(NFS_AT(
            rdata_008945E6, __builtin_offsetof(::nfs::copy::Rdata_008945E6, field_02)))));
}

// The three base policy slots publish AL without normalizing EAX.
__attribute__((naked, noipa)) bool NFS_THISCALL OutsidePointOfView(const CameraMover*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL RenderCarPointOfView(const CameraMover*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL DefaultMoverFlag(const CameraMover*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

void NFS_THISCALL Destroy_470a10(void* self) {
    static_cast<CameraMover*>(self)->Destroy();
}

void NFS_THISCALL Enter_468800(void* self) {
    static_cast<CameraMover*>(self)->AcquireView();
}

void NFS_THISCALL Leave_468840(void* self) {
    static_cast<CameraMover*>(self)->ReleaseView();
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00470890, nfs::camera::Construct_470890);
NFS_DIAGNOSTIC_CODE(0x00470890, nfs::camera::Construct_470890);
NFS_BIND_CODE(0x00468BB0, nfs::camera::DefaultMoverReply);
NFS_DIAGNOSTIC_CODE(0x00468BB0, nfs::camera::DefaultMoverReply);
NFS_BIND_CODE(0x004709E0, nfs::camera::DefaultMoverWord);
NFS_DIAGNOSTIC_CODE(0x004709E0, nfs::camera::DefaultMoverWord);
NFS_BIND_CODE(0x00470A10, nfs::camera::Destroy_470a10);
NFS_DIAGNOSTIC_CODE(0x00470A10, nfs::camera::Destroy_470a10);
NFS_BIND_CODE(0x00468800, nfs::camera::Enter_468800);
NFS_DIAGNOSTIC_CODE(0x00468800, nfs::camera::Enter_468800);
NFS_BIND_CODE(0x00468840, nfs::camera::Leave_468840);
NFS_DIAGNOSTIC_CODE(0x00468840, nfs::camera::Leave_468840);

NFS_BIND_CODE(0x00479790,
    nfs::memory::DeleteOwnedStorage<0x00479790, &nfs::camera::Destroy_470a10>);
NFS_DIAGNOSTIC_CODE(0x00479790,
    nfs::memory::DeleteOwnedStorage<0x00479790, &nfs::camera::Destroy_470a10>);

NFS_BIND_CODE(0x004709c0, nfs::camera::OutsidePointOfView);
NFS_DIAGNOSTIC_CODE(0x004709c0, nfs::camera::OutsidePointOfView);

NFS_BIND_CODE(0x004709d0, nfs::camera::RenderCarPointOfView);
NFS_DIAGNOSTIC_CODE(0x004709d0, nfs::camera::RenderCarPointOfView);

NFS_BIND_CODE(0x00470a00, nfs::camera::DefaultMoverFlag);
NFS_DIAGNOSTIC_CODE(0x00470a00, nfs::camera::DefaultMoverFlag);

NFS_BIND_CODE(0x00470970, nfs::camera::DefaultMoverSlot4);
NFS_DIAGNOSTIC_CODE(0x00470970, nfs::camera::DefaultMoverSlot4);

NFS_BIND_CODE(0x00468ae0, nfs::camera::DefaultMoverWallClearance);
NFS_DIAGNOSTIC_CODE(0x00468ae0, nfs::camera::DefaultMoverWallClearance);
