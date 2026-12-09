#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/car/render/car_attachment_source.h"
#include "game/car/render/car_effect_marker_catalog.h"
#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* NFS_THISCALL Add4OfSelf(const float*, float*, const float*);
float* NFS_THISCALL Scale4InPlaceOwn(float*, float);
void Subtract4IntoFirstArgument(float*, const float*, const float*);
}
namespace nfs::memory { void* AllocateSlot(SlotPool*); }
namespace nfs::world {
int NFS_THISCALL CollectMarkers_7445c0(void*, void*, const unsigned*, int);
}

namespace nfs::car {
namespace detail {
namespace {
constexpr CarEffectMarkerRecord kFallbackMarkerRecord{{}, kUseFallbackCarEffectMarkers, {}};
}

constinit const CarEffectMarkerRecord carEffectMarkerCatalog[kCarEffectMarkerRecordCount] = {
    kFallbackMarkerRecord, kFallbackMarkerRecord, kFallbackMarkerRecord,
    kFallbackMarkerRecord, kFallbackMarkerRecord, kFallbackMarkerRecord,
    kFallbackMarkerRecord, kFallbackMarkerRecord, kFallbackMarkerRecord,
    kFallbackMarkerRecord,
    kPrimaryCarEffectMarkers,
};
}  // namespace detail

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Store(unsigned address, unsigned word) { *reinterpret_cast<volatile Word*>(address) = word; }
unsigned char Byte(unsigned address) { return *reinterpret_cast<const volatile unsigned char*>(address); }
void* AllocateAnchor() {
    return memory::AllocateSlot(reinterpret_cast<memory::SlotPool*>(
        Read(NFS_AT(carEffectPositionPoolStorage))));
}
void Midpoint(unsigned corners, unsigned first, unsigned second, float* out) {
    math::Add4OfSelf(reinterpret_cast<const float*>(corners + first), out,
                     reinterpret_cast<const float*>(corners + second));
    math::Scale4InPlaceOwn(out, 0.5f);
}
AttachmentSourceEntry* ConstructPosition(AttachmentSourceEntry* node, const void* position) {
    const unsigned address = reinterpret_cast<unsigned>(position);
    const unsigned z = Read(address + 8);
    const unsigned y = Read(address + 4);
    const unsigned x = Read(address);
    return AttachmentSourceEntry::ConstructEntry(node, x, y, z);
}

__attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) void SubtractPending(
    float* output, const void* first, const void* second) {
    math::Subtract4IntoFirstArgument(output, static_cast<const float*>(first),
                                    static_cast<const float*>(second));
}

// Leave all three subtract words pending while the freshly loaded pool is
// passed to AllocateSlot. These are generated outgoing words, not a claim
// that the host helper has the original caller's absolute stack address.
__attribute__((naked, noipa)) void* SubtractThenAllocate(float*, const void*, const void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "pushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl 8(%%ebp)\n\tcall %P[sub]\n\t"
        "movl " NFS_ASM_AT(carEffectPositionPoolStorage, +0x0, 0x009b0950) ",%%eax\n\tpushl %%eax\n\tcall %P[allocate]\n\taddl $16,%%esp\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [sub] "i"(&SubtractPending), [allocate] "i"(&memory::AllocateSlot)
        : "memory", "cc");
}

// Native 7508F5..913: differenceY load, middleY capture, multiply, pending
// third word, middleX capture, add, one FSTP32, then raw Y/X and TC3 call.
__attribute__((naked, noipa)) AttachmentSourceEntry* ConstructRaised(
    AttachmentSourceEntry*, const float*, const float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "movl 16(%%ebp),%%eax\n\tmovl 12(%%ebp),%%edx\n\tflds 4(%%eax)\n\tmovl 4(%%edx),%%ecx\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat0p2, +0x0, 0x00895074) "\n\tpushl %%ecx\n\tmovl (%%edx),%%edx\n\t"
        "movl 12(%%ebp),%%eax\n\tfadds 8(%%eax)\n\tfstps (%%esp)\n\tpushl %%ecx\n\tpushl %%edx\n\t"
        "movl 8(%%ebp),%%ecx\n\tcall %P[construct]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [construct] "i"(&AttachmentSourceEntry::ConstructEntry) : "memory", "cc");
}
void Splice(EffectAnchorRing* ring, AttachmentSourceEntry* node) {
    // Allocation failure still performs all three publications, including
    // the native faulting null store; do not optimize it into a skipped node.
    asm volatile("" : "+r"(node) : : "memory");
    const unsigned head = reinterpret_cast<unsigned>(ring);
    const unsigned tail = Read(head + 4);
    Store(head + 4, reinterpret_cast<unsigned>(node));
    Store(tail, reinterpret_cast<unsigned>(node));
    Store(reinterpret_cast<unsigned>(node), head);
}
} // namespace

AttachmentSourceEntry* AttachmentSourceEntry::ConstructBorrowed(
    AttachmentSourceEntry* self, const volatile unsigned* arguments) {
    const unsigned y = arguments[1];
    const unsigned x = arguments[0];
    self->positionBits[0] = x;
    const unsigned z = arguments[2];
    self->transform = nullptr;
    self->positionBits[1] = y;
    self->positionBits[2] = z;
    return self;
}
AttachmentSourceEntry* AttachmentSourceEntry::Initialize(unsigned x, unsigned y, unsigned z) {
    const volatile unsigned arguments[] = {x, y, z};
    return ConstructBorrowed(this, arguments);
}
AttachmentSourceEntry* NFS_THISCALL AttachmentSourceEntry::ConstructEntry(
    AttachmentSourceEntry*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12"
        : : [body] "i"(&AttachmentSourceEntry::ConstructBorrowed) : "memory", "cc");
}

// F=(incoming E-4 aligned down to16)-80h. Vectors occupy the exact scratch
// homes exposed to Add/Scale/Subtract; loop and saved owner may be reloaded.
struct __attribute__((may_alias)) CarAttachmentSource::SeedFrame {
    unsigned saved[3];
    unsigned char unk_0c[12];
    volatile unsigned index;
    volatile unsigned savedSelf;
    float middle[5][4];
    float difference[4];
};
unsigned CarAttachmentSource::SeedIncoming(CarAttachmentSource* self, SeedFrame* frame,
                                         const volatile unsigned* argument, unsigned reply) {
    static_assert(sizeof(SeedFrame) == 0x80);
    static_assert(offsetof(SeedFrame, index) == 0x18);
    static_assert(offsetof(SeedFrame, savedSelf) == 0x1c);
    static_assert(offsetof(SeedFrame, middle) == 0x20);
    static_assert(offsetof(SeedFrame, difference) == 0x70);
    if (reply == 0) return reply;
    const unsigned seeded = Byte(reinterpret_cast<unsigned>(self) + 0x158);
    reply = (reply & 0xffffff00u) | seeded;
    if (seeded != 0) return reply;
    const unsigned corners = *argument;
    frame->index = 0;
    unsigned index = 0;
    do {
        reply = index * static_cast<unsigned>(sizeof(CarEffectMarkerRecord));
        const auto* const record = CarEffectMarkerRecordAt(index);
        const unsigned count = static_cast<const volatile CarEffectMarkerRecord*>(record)->count;
        auto* const ring = reinterpret_cast<EffectAnchorRing*>(
            reinterpret_cast<unsigned>(self) + 0x15cu + index * 8u);
        if (count != kUseFallbackCarEffectMarkers) {
            if (count != 0) reply = static_cast<unsigned>(world::CollectMarkers_7445c0(
                self, ring, record->hashes, static_cast<int>(count)));
        } else if (index <= 9) {
            AttachmentSourceEntry* node;
            if (index == 0) {
                node = static_cast<AttachmentSourceEntry*>(AllocateAnchor());
                if (node != nullptr) {
                    node->transform = nullptr;
                    node->positionBits[0] = 0;
                    node->positionBits[1] = 0;
                    node->positionBits[2] = 0;
                }
            } else if (index <= 4) {
                constexpr unsigned pairs[][2] = {{0,0x10},{0x20,0x30},{0,0x30},{0x10,0x20}};
                float* const middle = frame->middle[index-1];
                Midpoint(corners, pairs[index-1][0], pairs[index-1][1], middle);
                node = static_cast<AttachmentSourceEntry*>(AllocateAnchor());
                if (node != nullptr) node = ConstructPosition(node, middle);
            } else if (index <= 8) {
                node = static_cast<AttachmentSourceEntry*>(AllocateAnchor());
                if (node != nullptr) node = ConstructPosition(node,
                    reinterpret_cast<const void*>(corners + (index-5)*0x10u));
            } else {
                Midpoint(corners, 0, 0x10, frame->middle[4]);
                node = static_cast<AttachmentSourceEntry*>(SubtractThenAllocate(frame->difference,
                    reinterpret_cast<const void*>(corners), reinterpret_cast<const void*>(corners+0x10)));
                if (node != nullptr) node = ConstructRaised(node, frame->middle[4], frame->difference);
            }
            reply = reinterpret_cast<unsigned>(node);
            Splice(ring, node);
        }
        index = frame->index + 1u;
        frame->index = index;
        if (static_cast<int>(index) >= static_cast<int>(kCarEffectMarkerRecordCount)) break;
        self = reinterpret_cast<CarAttachmentSource*>(frame->savedSelf);
    } while (true);
    auto* const finalSelf = reinterpret_cast<CarAttachmentSource*>(frame->savedSelf);
    finalSelf->anchorsSeeded = 1;
    return reply;
}
void CarAttachmentSource::SeedEffectAnchors(void* corners) {
    SeedFrame frame;
    const unsigned initial = Read(reinterpret_cast<unsigned>(this) + 0x88);
    frame.savedSelf = reinterpret_cast<unsigned>(this);
    const volatile unsigned argument = reinterpret_cast<unsigned>(corners);
    SeedIncoming(this, &frame, &argument, initial);
}
unsigned NFS_THISCALL CarAttachmentSource::SeedEffectAnchorsEntry(CarAttachmentSource*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $0x74,%%esp\n\tpushl %%ebx\n\t"
        ".cfi_escape 0x10,3,8,0x75,0,0x09,0xf0,0x1a,0x09,0x88,0x22\n\t"
        "pushl %%esi\n\t.cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x09,0x84,0x22\n\t"
        "movl 0x88(%%ecx),%%eax\n\tpushl %%edi\n\t"
        ".cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x09,0x80,0x22\n\t"
        "movl %%ecx,0x1c(%%esp)\n\t"
        "pushl %%eax\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tleal 8(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "addl $16,%%esp\n\tpopl %%edi\n\t.cfi_restore 7\n\tpopl %%esi\n\t.cfi_restore 6\n\tpopl %%ebx\n\t.cfi_restore 3\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [body] "i"(&CarAttachmentSource::SeedIncoming) : "memory", "cc");
    // CFI expressions locate the three saved registers through aligned EBP:
    // (EBP & -16)-78h/-7Ch/-80h. CFA itself remains EBP+8.
}
} // namespace nfs::car

NFS_BIND_CODE(0x00737440, nfs::car::AttachmentSourceEntry::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00737440, nfs::car::AttachmentSourceEntry::ConstructEntry);
NFS_BIND_CODE(0x00750610, nfs::car::CarAttachmentSource::SeedEffectAnchorsEntry);
NFS_DIAGNOSTIC_CODE(0x00750610, nfs::car::CarAttachmentSource::SeedEffectAnchorsEntry);
