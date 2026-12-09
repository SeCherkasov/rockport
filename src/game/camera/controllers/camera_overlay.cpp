#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/camera_overlay.h"
#include "game/frontend/screens/screen_stack.h"

#include "core/hook.h"
#include "core/original_data/copy.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::memory {
void* BumpAllocate(unsigned);
void* AccountForBlock(void*);
}
namespace nfs::message {
void* NFS_THISCALL Construct_62d450(void*);
}
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
}

namespace nfs::camera {
namespace {
struct CameraOverlayDescriptor {
    std::uint8_t kind;
    std::uint8_t reserved[3];
    const void* packageName;
};

struct CameraOverlayTable {
    CameraOverlayDescriptor descriptors[5];
    std::uint32_t unk_28;
    std::uint32_t unk_2C;
};

static_assert(sizeof(CameraOverlayDescriptor) == 8);
static_assert(offsetof(CameraOverlayDescriptor, packageName) == 4);
static_assert(offsetof(CameraOverlayTable, unk_28) == 0x28);
static_assert(offsetof(CameraOverlayTable, unk_2C) == 0x2c);
static_assert(sizeof(CameraOverlayTable) == 0x30);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_REF(rdata_008948DF);
NFS_COPY_REF(rdata_008948F8);
NFS_COPY_REF(rdata_0089490C);
NFS_COPY_REF(rdata_00894920);
NFS_COPY_REF(rdata_00894930);

constinit CameraOverlayTable cameraOverlayTable = {
    {
        {0, {}, rdata_00894930_ref},
        {1, {}, rdata_00894920_ref},
        {2, {}, rdata_0089490C_ref},
        {3, {}, rdata_008948F8_ref},
        {4, {}, rdata_008948DF_ref + 0x1},
    },
    0x00800000u, 0x7e800000u
};
#endif

const volatile auto& CameraOverlayDescriptors() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraOverlayTable.descriptors;
#else
    return reinterpret_cast<const volatile CameraOverlayTable*>(0x008edeecu)->descriptors;
#endif
}

using RawWord = unsigned __attribute__((may_alias));
using RawByte = unsigned char __attribute__((may_alias));

volatile RawByte& Selection() {
    return *reinterpret_cast<volatile RawByte*>(reinterpret_cast<unsigned>(&::nfs::camera::CurrentCameraTrackDisplayState().overlaySelection));
}
void* ScreenStack() {
    return *reinterpret_cast<void* const volatile*>(NFS_AT(publishedFrontendController));
}

struct ShowState {
    volatile RawWord* actualKind;
    unsigned heldKind;
    volatile int credit;
};

// Native86A180 pushes size before reading the allocation from the reused
// original formal. AccountForBlock charges the event arena; it is not free().
__attribute__((naked, noipa)) void AccountFailedEvent(const volatile RawWord*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "movl 8(%%ebp),%%edx\n\tpushl $8\n\tmovl (%%edx),%%eax\n\t"
        "pushl %%eax\n\tcall %c[account]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [account] "i"(&memory::AccountForBlock) : "memory");
}

// Native46EA9C leaves flags pending while the held kind is pushed, credit
// is retired and selection is published. Name's argument is removed before
// pushing its answer; the original mode word then belongs to PushUncontrolled's RET8.
__attribute__((naked, noipa)) void PublishAndPush(unsigned, volatile int*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-12\n\t"
        "movl 8(%%ebp),%%ebx\n\tmovl 12(%%ebp),%%edx\n\t"
        "pushl $0x67\n\tpushl %%ebx\n\tmovl $-1,(%%edx)\n\t"
        "movb %%bl,%c[selection]\n\tcall %c[name]\n\t"
        "movl %c[stack],%%ecx\n\taddl $4,%%esp\n\tpushl %%eax\n\t"
        "call %c[push]\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [selection] "i"(reinterpret_cast<unsigned>(&::nfs::camera::CurrentCameraTrackDisplayState().overlaySelection)),
            [stack] "i"(NFS_AT(publishedFrontendController)),
            [name] "i"(&CameraOverlay::Name),
            [push] "i"(&frontend::screen_stack_entries::PushUncontrolled) : "memory");
}

void ShowBody(void* payload) {
    auto& state = *static_cast<ShowState*>(payload);
    if (static_cast<unsigned char>(state.heldKind) == 0)
        return;
    const unsigned char current = Selection();
    if ((current & 0x7f) != 0 && (current & 0x80) == 0)
        return;

    void* const event = memory::BumpAllocate(8);
    *state.actualKind = reinterpret_cast<unsigned>(event);
    state.credit = 0;
    if (event != nullptr)
        message::Construct_62d450(event);
    PublishAndPush(state.heldKind, &state.credit);
}
void UnwindShow(void* payload) {
    auto& state = *static_cast<ShowState*>(payload);
    if (state.credit == 0)
        AccountFailedEvent(state.actualKind);
}
}  // namespace

int NFS_FASTCALL CameraOverlay::Index(unsigned char kind) {
    const auto& records = CameraOverlayDescriptors();
    for (int index = 0; index != 5; ++index)
        if (records[index].kind == kind)
            return index;
    return 0;
}

const char* CameraOverlay::Name(unsigned char kind) {
    const auto& records = CameraOverlayDescriptors();
    for (unsigned index = 0; index != 5; ++index)
        if (records[index].kind == kind)
            return static_cast<const char*>(records[index].packageName);
    return static_cast<const char*>(records[0].packageName);
}

unsigned char CameraOverlay::Step(unsigned char kind, int delta) {
    const auto& records = CameraOverlayDescriptors();
    unsigned found = 0;
    for (unsigned index = 0; index != 5; ++index) {
        if (records[index].kind == kind) {
            found = index;
            break;
        }
    }
    // Native ADD/LEA wrap as words before the signed remainder operation.
    unsigned slot = found + static_cast<unsigned>(delta);
    if (__builtin_bit_cast(int, slot) < 0)
        slot += ((0xffffffffu - slot) / 5u) * 5u + 5u;
    const int remainder = __builtin_bit_cast(int, slot) % 5;
    return records[static_cast<unsigned>(remainder)].kind;
}

void CameraOverlay::Show(unsigned kind) {
    ShowState state{&kind, kind, -1};
    platform::RunWithRuntimeCleanup(ShowBody, UnwindShow, &state);
}

void CameraOverlay::Hide() {
    const unsigned char kind = Selection() & 0x7fu;
    if (kind == 0)
        return;
    const char* name = Name(kind);
    if (!frontend::NameExists_516b50(ScreenStack(), name)) {
        Selection() = Selection() | 0x80u;
        return;
    }
    // The existence callback can replace the current selection or engine.
    name = Name(Selection() & 0x7fu);
    frontend::ScreenPackageStack::Current()->PopUncontrolledPackage(name);
    Selection() = 0;
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046e9a0, nfs::camera::CameraOverlay::Index);
NFS_DIAGNOSTIC_CODE(0x0046e9a0, nfs::camera::CameraOverlay::Index);
NFS_BIND_CODE(0x0046e9c0, nfs::camera::CameraOverlay::Name);
NFS_DIAGNOSTIC_CODE(0x0046e9c0, nfs::camera::CameraOverlay::Name);
NFS_BIND_CODE(0x0046e9f0, nfs::camera::CameraOverlay::Step);
NFS_DIAGNOSTIC_CODE(0x0046e9f0, nfs::camera::CameraOverlay::Step);
NFS_BIND_CODE(0x0046ea50, nfs::camera::CameraOverlay::Show);
NFS_DIAGNOSTIC_CODE(0x0046ea50, nfs::camera::CameraOverlay::Show);
NFS_BIND_CODE(0x0046eae0, nfs::camera::CameraOverlay::Hide);
NFS_DIAGNOSTIC_CODE(0x0046eae0, nfs::camera::CameraOverlay::Hide);
