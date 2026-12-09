#if defined(__i386__)
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/camera_track_selection.h"

#include "game/camera/controllers/camera_track_kinds.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::math {
bool Sub_47fe10(void*, int, const void*);
long double RandomScaled(float);
}

namespace nfs::copy {
NFS_COPY_REF(nosFieldToken);
NFS_COPY_REF(rdata_008953C8);
NFS_COPY_CODE(4647792);
NFS_COPY_CODE(4647840);
}  // namespace nfs::copy

namespace nfs::camera {

alignas(16) constinit CameraTrackKindTable cameraTrackKinds = {
    {copy::nosFieldToken_ref, 0u, copy::rdata_008953C8_ref, 0u,
     &copy::nfs_code_4647792, &copy::nfs_code_4647840},
    {}, {}, {}, {}, {}
};

struct __attribute__((may_alias)) CameraTrackSelection::Arguments {
    void* volatile subject;
    ICERecord* volatile groups;
    volatile int count;
};
struct CameraTrackSelection::Candidate {
    void* volatile track;
    volatile unsigned weightBits;
    volatile unsigned char flag;
};

namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T* Offset(T* p, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(p) + bytes);
}
int Increment(int value) { return __builtin_bit_cast(int, static_cast<unsigned>(value) + 1u); }
int Difference(int a, int b) { return __builtin_bit_cast(int, static_cast<unsigned>(a) - static_cast<unsigned>(b)); }
int Add(int a, int b) { return __builtin_bit_cast(int, static_cast<unsigned>(a) + static_cast<unsigned>(b)); }
int NodeCount(const ICERecord& record) { return __builtin_bit_cast(int, record.linkedCount); }
ICERecord* RecordAt(ICERecord* base, int index) {
    return Offset(base, static_cast<unsigned>(index) * 20u);
}
float* WeightAt(float* base, int index) { return Offset(base, static_cast<unsigned>(index) * 4u); }
using WeightCallback = long double(void*);
using FlagCallback = unsigned char(void*);
volatile CameraTrackKind* FindKind(unsigned key) {
    for (volatile auto& entry : CameraTrackKinds()) {
        if (entry.key == key) return &entry;
    }
    // Native deliberately dereferences the missing descriptor at +10/+14.
    return Opaque<volatile CameraTrackKind*>(nullptr);
}

bool Positive(const volatile float& value) {
    unsigned answer;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tsete %%al\n\tmovzbl %%al,%%eax"
        : "=a"(answer) : [value] "m"(value), [zero] "m"(NFS_OBJ(sharedFloatZero))
        : "cc", "st", "memory");
    return answer != 0;
}
bool NeedsFilter(const volatile float& value) {
    unsigned answer;
    asm volatile("flds %[value]\n\tfcomps %[ten]\n\tfnstsw %%ax\n\t"
                 "testb $1,%%ah\n\tsetne %%al\n\tmovzbl %%al,%%eax"
        : "=a"(answer) : [value] "m"(value), [ten] "m"(NFS_OBJ(sharedCameraAndMathFloat10))
        : "cc", "st", "memory");
    return answer != 0;
}
bool HoldGroupWeight(const float& source, volatile float& held) {
    unsigned answer;
    asm volatile("flds %[source]\n\tfsts %[held]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tsete %%al\n\tmovzbl %%al,%%eax"
        : "=a"(answer), [held] "=m"(held)
        : [source] "m"(source), [zero] "m"(NFS_OBJ(sharedFloatZero))
        : "cc", "st", "memory");
    return answer != 0;
}

struct WeightStage {
    void* const volatile* subject;
    WeightCallback* callback;
    float* weight;
    volatile float* total;
};
// FST32 publishes the weight, but total adds the still-wide callback result.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishWeight(WeightStage& stage) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("movl 4(%%ebx),%%eax\n\ttestl %%eax,%%eax\n\tjz 1f\n\t"
        "movl (%%ebx),%%ecx\n\tpushl (%%ecx)\n\tcall *%%eax\n\taddl $4,%%esp\n\tjmp 2f\n\t"
        "1: flds %[zero]\n\t2: cmpb $0,%[bonusFlag]\n\tje 3f\n\tfadds %[minimum]\n\t"
        "3: fcoms %[minimum]\n\tfnstsw %%ax\n\tmovl 8(%%ebx),%%edi\n\t"
        "testb $1,%%ah\n\tjnz 4f\n\tfsts (%%edi)\n\tmovl 12(%%ebx),%%esi\n\t"
        "fadds (%%esi)\n\tfstps (%%esi)\n\tjmp 5f\n\t"
        "4: fstp %%st(0)\n\tmovl $0,(%%edi)\n\t5:"
        : : "b"(&stage), [zero] "m"(NFS_OBJ(sharedFloatZero)),
          [bonusFlag] "m"(Global<volatile unsigned char>(NFS_AT(bss_0091103A))),
          [minimum] "m"(NFS_OBJ(earlySharedFloat0p1))
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateCandidates(ICERecord* const volatile* actualGroups, unsigned bytes, ICERecord*& heldGroups) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* block;
    ICERecord* groups;
    asm volatile("pushl %%esi\n\tcall %c[allocate]\n\tmovl (%%ebx),%%edx\n\taddl $4,%%esp"
        : "=a"(block), "=d"(groups)
        : "b"(actualGroups), "S"(bytes),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    heldGroups = groups;
    return block;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishFlag(void* const volatile* subject, FlagCallback* callback) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("testl %%ebx,%%ebx\n\tjz 1f\n\tpushl (%%esi)\n\tcall *%%ebx\n\t"
        "addl $4,%%esp\n\tmovb %%al,%[flag]\n\tjmp 2f\n\t1: movb $0,%[flag]\n\t2:"
        : : "S"(subject), "b"(callback), [flag] "m"(CurrentCameraTrackDisplayState().directionFlip)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
unsigned RawWeight(const volatile float& weight) {
    unsigned bits;
    asm volatile("movl %1,%0" : "=r"(bits) : "m"(weight) : "memory");
    return bits;
}
void GroupShare(int count, volatile float& share) {
    asm volatile("fildl %[count]\n\tfdivrs %[one]\n\tfstps %[share]"
        : [share] "=m"(share) : [count] "m"(count), [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface, .unity))
        : "st", "memory");
}
void ScaleWeight(volatile unsigned& weightBits, const volatile float& share) {
    asm volatile("flds %[share]\n\tfmuls %[weight]\n\tfstps %[weight]"
        : [weight] "+m"(weightBits) : [share] "m"(share) : "st", "memory");
}

struct DrawStage {
    const volatile float* total;
    void* const volatile* candidates;
    int taken;
    void* volatile* result;
};
// Keep the roll in ST0, including every subtraction and unordered compare.
// Random's word is still pending when the candidate-base cell is read.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* DrawCandidate(DrawStage& stage) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* base;
    asm volatile("movl (%%ebx),%%eax\n\tpushl (%%eax)\n\tcall %c[random]\n\t"
        "movl 4(%%ebx),%%esi\n\tmovl (%%esi),%%esi\n\taddl $4,%%esp\n\t"
        "xorl %%ecx,%%ecx\n\tmovl 8(%%ebx),%%edi\n\ttestl %%edi,%%edi\n\tjle 2f\n\t"
        "leal 4(%%esi),%%edx\n\t1: flds (%%edx)\n\tfld %%st(1)\n\tfcomp %%st(1)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 3f\n\tincl %%ecx\n\t"
        // Native DE E9: roll -= weight, then pop weight.
        ".byte 0xde,0xe9\n\taddl $12,%%edx\n\tcmpl %%edi,%%ecx\n\tjl 1b\n\t"
        "2: movl (%%esi),%%edx\n\tfstp %%st(0)\n\tjmp 6f\n\t"
        "3: leal (%%ecx,%%ecx,2),%%eax\n\tfstp %%st(0)\n\t"
        "movl (%%esi,%%eax,4),%%edx\n\tfstp %%st(0)\n\t"
        "movzbl 8(%%esi,%%eax,4),%%ecx\n\tmovl 12(%%ebx),%%edi\n\t"
        "movl %%edx,(%%edi)\n\tmovb %%cl,%[flag]\n\ttestl %%edx,%%edx\n\tjnz 5f\n\t"
        "4: movl (%%esi),%%edx\n\t6: movzbl 8(%%esi),%%ecx\n\tmovl 12(%%ebx),%%edi\n\t"
        "movl %%edx,(%%edi)\n\tmovb %%cl,%[flag]\n\t5: movl %%esi,%%eax"
        : "=a"(base) : "b"(&stage), [random] "i"(&math::RandomScaled),
          [flag] "m"(CurrentCameraTrackDisplayState().directionFlip)
        : "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return base;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* ReleaseWeightsAndReturn(float* weights, void* const volatile* result) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* answer;
    asm volatile("pushl %%ebx\n\tcall %c[release]\n\tmovl (%%esi),%%eax\n\taddl $4,%%esp"
        : "=a"(answer) : "b"(weights), "S"(result), [release] "i"(&memory::runtime::Release)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
}  // namespace

CameraTrackSelection::CameraTrackSelection(Arguments* incoming)
    : incoming_(incoming), result_(nullptr), initialCount_(incoming->count), total_(0.0f),
      weights_(static_cast<float*>(memory::runtime::Allocate(static_cast<unsigned>(initialCount_) * 4u))),
      candidates_(nullptr), taken_(0) {}

void CameraTrackSelection::WeighGroups() {
    ICERecord* const groups = incoming_->groups;
    float* const weights = weights_;
    for (int index = 0; index < initialCount_; index = Increment(index)) {
        volatile CameraTrackKind* const kind = FindKind(RecordAt(groups, index)->key);
        WeightStage stage{&incoming_->subject, reinterpret_cast<WeightCallback*>(kind->weight), WeightAt(weights, index), &total_};
        PublishWeight(stage);
    }
}
int CameraTrackSelection::CountCandidateSlots() {
    ICERecord* const groups = incoming_->groups;
    float* const weights = weights_;
    int room = 0;
    for (int index = 0; index < initialCount_; index = Increment(index)) {
        if (Positive(*WeightAt(weights, index))) room = Add(room, NodeCount(*RecordAt(groups, index)));
    }
    return room;
}
void CameraTrackSelection::AppendTrack(Candidate* next, void* track, const volatile float& weight) {
    const unsigned bits = RawWeight(weight);
    next->track = track;
    next->weightBits = bits;
    next->flag = static_cast<volatile unsigned char&>(CurrentCameraTrackDisplayState().directionFlip);
    taken_ = Increment(taken_);
}
void CameraTrackSelection::CollectGroup(ICERecord* group, volatile float& weight) {
    const int first = taken_;
    int index = 0;
    int count = NodeCount(*group);
    if (count > 0) {
        Candidate* next = Offset(candidates_, static_cast<unsigned>(taken_) * 12u);
        do {
            void* const head = &group->links;
            void* track = stl::RingNodeAt_45d380(head, static_cast<unsigned>(index));
            if (track == head) track = Opaque<void*>(nullptr);
            if (Global<volatile short>(reinterpret_cast<unsigned>(track) + 0x14u) >= 1) {
                const unsigned name = reinterpret_cast<unsigned>(track) + 0x28u;
                if (name != 0 && Global<volatile unsigned char>(name) != 0) {
                    volatile CameraTrackKind* const kind = FindKind(group->key);
                    PublishFlag(&incoming_->subject, reinterpret_cast<FlagCallback*>(kind->flag));
                    bool accept = true;
                    if (NeedsFilter(weight)) {
                        accept = math::Sub_47fe10(reinterpret_cast<void*>(name), 0, incoming_->subject);
                        if (accept) accept = !ICEManager::WasTrackRecentlyUsed(track);
                    }
                    if (accept) {
                        AppendTrack(next, track, weight);
                        next = Offset(next, 12u);
                    }
                    static_cast<volatile unsigned char&>(CurrentCameraTrackDisplayState().directionFlip) = 0;
                }
            }
            count = NodeCount(*group);
            index = Increment(index);
        } while (index < count);
    }
    ShareGroupWeight(first);
}
void CameraTrackSelection::ShareGroupWeight(int first) {
    const int added = Difference(taken_, first);
    if (added <= 0) return;
    volatile float share;
    GroupShare(added, share);
    for (int index = first; index < taken_; index = Increment(index)) {
        Candidate* const candidate = Offset(candidates_, static_cast<unsigned>(index) * 12u);
        ScaleWeight(candidate->weightBits, share);
    }
}
void CameraTrackSelection::CollectTracks(ICERecord* groups) {
    int index = 0;
    do {
        volatile float weight;
        if (HoldGroupWeight(*WeightAt(weights_, index), weight)) CollectGroup(groups, weight);
        const int count = incoming_->count;
        index = Increment(index);
        groups = Offset(groups, 20u);
        if (index >= count) break;
    } while (true);
}
void CameraTrackSelection::DrawTrack() {
    if (taken_ <= 0) return;
    DrawStage stage{&total_, reinterpret_cast<void* const volatile*>(&candidates_), taken_, &result_};
    void* const held = DrawCandidate(stage);
    // Selection holds this base across Random and the winner publications.
    memory::runtime::Release(held);
}
void* CameraTrackSelection::ReadIncoming(Arguments* incoming) {
    static_assert(sizeof(Arguments) == 12);
    static_assert(sizeof(Candidate) == 12);
    if (incoming->subject == nullptr) return nullptr;
    CameraTrackSelection selection(incoming);
    if (selection.initialCount_ > 0) {
        selection.WeighGroups();
        if (Positive(selection.total_)) {
            const int room = selection.CountCandidateSlots();
            if (room > 0) {
                ICERecord* groups;
                selection.candidates_ = static_cast<Candidate*>(AllocateCandidates(
                    &incoming->groups, static_cast<unsigned>(room) * 12u, groups));
                selection.CollectTracks(groups);
                if (selection.taken_ > 0) selection.DrawTrack();
                else memory::runtime::Release(selection.candidates_);
            }
        }
    }
    // Native has no cleanup action for throwing callbacks; do not add one.
    return ReleaseWeightsAndReturn(selection.weights_, &selection.result_);
}
void* CameraTrackSelection::Choose(void*, ICERecord*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&ReadIncoming) : "memory");
}
__attribute__((naked, noipa))
void* Choose_4804a0(void*, unsigned char*, int) {
    asm volatile("jmp %c[owner]" : : [owner] "i"(&CameraTrackSelection::Choose) : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x004804a0, nfs::camera::Choose_4804a0);
NFS_DIAGNOSTIC_CODE(0x004804a0, nfs::camera::Choose_4804a0);

#endif
