#include "game/car/physics/articulation_binding.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"


namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
typedef const volatile Word* PoseTable __attribute__((may_alias));
using PoseFn = const unsigned* NFS_THISCALL(void*);
using InvertFn = void(unsigned*);
using CarryFn = void(const float*, const unsigned*, float*);

struct BodyFrame {
    unsigned words[16];

    void CaptureInverse(void* body) {
        PoseTable table = *static_cast<const volatile PoseTable*>(body);
        const unsigned* const source = reinterpret_cast<PoseFn*>(table[6])(body);
        // The position table is captured after the matrix callback and before
        // the sixteen raw copies. Its slot0 is read after those copies.
        table = *static_cast<const volatile PoseTable*>(body);
        asm volatile("" : "+r"(table) :: "memory");
        CopyWords(words, source, 16);
        const unsigned* const position = reinterpret_cast<PoseFn*>(table[0])(body);
        const auto* point = reinterpret_cast<const volatile Word*>(position);
        unsigned x = point[0];
        unsigned y = point[1];
        unsigned z = point[2];
        asm volatile("" : "+r"(x), "+r"(y), "+r"(z) :: "memory");
        auto* output = reinterpret_cast<volatile Word*>(words);
        output[13] = y;
        output[12] = x;
        output[14] = z;
        output[15] = 0x3f800000u;
        CodeAt<InvertFn>(0x005c8cc0u)(words);
    }
};

struct LocalAnchor {
    float point[3];
    unsigned unk_0c;
};
static_assert(sizeof(BodyFrame) == 0x40);
static_assert(sizeof(LocalAnchor) == 0x10);
} // namespace

struct ArticulationRegistry::WorldJoin {
    volatile unsigned* incoming;
    void* first;
    BodyFrame firstFrame;
    BodyFrame secondFrame;
    LocalAnchor firstAnchor;
    LocalAnchor secondAnchor;
    void* allocation = nullptr;
    volatile int allocationCredit = -1;
    unsigned result = 0;

    WorldJoin(volatile unsigned* actual, void* heldFirst)
        : incoming(actual), first(heldFirst) {}

    static void Run(void* payload) {
        auto& state = *static_cast<WorldJoin*>(payload);
        void* first = state.first;
        asm volatile("" : "+r"(first) :: "memory");
        ArticulationRegistry::Release(first);
        // Original S8 is read after the first Release, then held through all
        // following callbacks. The point S12 and flags S16 stay late below.
        void* second = reinterpret_cast<void*>(state.incoming[1]);
        asm volatile("" : "+r"(second) :: "memory");
        ArticulationRegistry::Release(second);

        state.firstFrame.CaptureInverse(first);
        state.secondFrame.CaptureInverse(second);
        const float* worldPoint = reinterpret_cast<const float*>(state.incoming[2]);
        asm volatile("" : "+r"(worldPoint) :: "memory");
        CodeAt<CarryFn>(0x00486610u)(worldPoint, state.firstFrame.words,
                                    state.firstAnchor.point);
        CodeAt<CarryFn>(0x00486610u)(worldPoint, state.secondFrame.words,
                                    state.secondAnchor.point);

        state.allocation = memory::FastMemAlloc(memory::kFastMem, 0x4cu, nullptr);
        asm volatile("" ::: "memory");
        state.allocationCredit = 0;
        auto* binding = static_cast<ArticulationBinding*>(state.allocation);
        if (binding != nullptr) {
            const unsigned flags = state.incoming[3];
            binding = static_cast<ArticulationBinding*>(ArticulationBinding::Construct(
                binding, first, state.firstAnchor.point, second,
                state.secondAnchor.point, flags));
        }
        // Keep the original null-allocation path and its raw link stores.
        asm volatile("" : "+r"(binding) :: "memory");
        ArticulationRegistry::LinkAtTail(binding);
        state.result = binding->key;
        asm volatile("" ::: "memory");
        state.allocationCredit = -1;
    }

    static void Unwind(void* payload) {
        auto& state = *static_cast<WorldJoin*>(payload);
        if (state.allocationCredit != 0) return;
        state.allocationCredit = -1;
        asm volatile("" ::: "memory");
        // FunctionInfo8CCBFC / row8CCBF4 / action86ADE0.
        memory::FastMem::ReleaseBlock(state.allocation, 0x4cu);
    }

    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Enter(void* first, volatile unsigned* incoming) {
        WorldJoin state{incoming, first};
        platform::RunWithRuntimeCleanup(&Run, &Unwind, &state);
        return state.result;
    }
};

__attribute__((naked))
unsigned ArticulationRegistry::JoinAtWorldPoint(void*, void*, const float*, unsigned) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "leal 4(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret" : : [run] "i"(&WorldJoin::Enter) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048ce70, nfs::car::ArticulationRegistry::JoinAtWorldPoint);
NFS_DIAGNOSTIC_CODE(0x0048ce70, nfs::car::ArticulationRegistry::JoinAtWorldPoint);
