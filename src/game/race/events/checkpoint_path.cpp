#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/race/events/checkpoint_path.h"
#include "game/race/events/route_math.h"
#include "game/world/roads/road_network_publication.h"

#include <bit>
#include "core/hook.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/containers/ordered_tree_copy.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/legacy/memory.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/wroadnav.h"
#include "platform/runtime_cleanup.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Existing navigation and tree policies are accepted boundaries.
namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void*);
void NFS_THISCALL Destructor_76e220(void*);
}
namespace nfs::ai { unsigned char NFS_THISCALL FirstMarkedSlot_765350(void*); }
namespace nfs::race {
void* NFS_THISCALL FindPlaceShort_5f2290(void*, void*, const short*);
void* NFS_THISCALL FindPlaceFloat_5f96e0(void*, void*, const float*);
struct InsertCursor_5f6990;
InsertCursor_5f6990* SetDifference_5f6990(InsertCursor_5f6990*, void*, void*,
                                        void*, void*, void*, void*);
template<unsigned> void NFS_THISCALL ClearTree_5f7d40(void*);
}
namespace nfs::containers {
void NFS_THISCALL DestroyTree_5fa8e0(OrderedTreeStorage*);
}

namespace nfs::race {
namespace {
using Word = unsigned __attribute__((may_alias));
using UnalignedWord = unsigned __attribute__((may_alias, aligned(1)));
using Float = float __attribute__((may_alias));
using Half = short __attribute__((may_alias));
unsigned Address(const volatile void* p) { return reinterpret_cast<unsigned>(p); }
void* Pointer(unsigned p) { return reinterpret_cast<void*>(p); }
unsigned Read(unsigned p) { return *reinterpret_cast<const volatile Word*>(p); }
void Write(unsigned p, unsigned value) { *reinterpret_cast<volatile Word*>(p) = value; }
unsigned char Byte(unsigned p) { return *reinterpret_cast<const volatile unsigned char*>(p); }
short SignedWord(unsigned p) { return *reinterpret_cast<const volatile Half*>(p); }
int Signed(unsigned value) { return std::bit_cast<int>(value); }

// Native frame base is original E-3E8. Unused words remain untouched.
struct Frame {
    volatile Word* words;
    volatile Word& Cell(unsigned offset) { return words[offset / 4]; }
    void* At(unsigned offset) {
        return reinterpret_cast<unsigned char*>(const_cast<Word*>(words)) + offset;
    }
    volatile Float& Real(unsigned offset) {
        return *reinterpret_cast<volatile Float*>(At(offset));
    }
    void CreditByte(unsigned value) {
        *reinterpret_cast<volatile unsigned char*>(At(0x3e4)) = value;
    }
};
using EraseRoads = void NFS_THISCALL(void*, void**, void*, void*);
using ErasePaths = void NFS_THISCALL(void*, void**, void*, void*);
using Advance = void NFS_THISCALL(void*, unsigned, const void*, unsigned);
using TidyRoads = void NFS_THISCALL(void*);

void RefreshParameters(unsigned race) {
    auto* first = reinterpret_cast<attrib::GameplayVault*>(Read(race + 0xcu));
    if (first != nullptr && Read(Address(first)) == 0u) {
        auto* manager = ::nfs::attrib::GameplayManager::Current();
        manager->LoadVault(first);
    }
    auto* second = reinterpret_cast<attrib::GameplayVault*>(Read(race + 0x10u));
    if (second != nullptr && Read(Address(second)) == 0u) {
        auto* manager = ::nfs::attrib::GameplayManager::Current();
        manager->LoadVault(second);
    }
    RaceParameters::CountRoutePointAttributes(
        reinterpret_cast<attrib::CollectionHandle*>(Read(race + 8u)));
}

template<unsigned Nil>
unsigned Next(unsigned node) {
    if (Byte(node + Nil) != 0) return node;
    const unsigned right = Read(node + 8u);
    if (Byte(right + Nil) == 0) {
        node = right;
        for (;;) {
            const unsigned left = Read(node);
            if (Byte(left + Nil) != 0) return node;
            node = left;
        }
    }
    unsigned parent = Read(node + 4u);
    while (Byte(parent + Nil) == 0 && node == Read(parent + 8u)) {
        node = parent;
        parent = Read(parent + 4u);
    }
    return parent;
}

void Open(Frame& frame, unsigned base, unsigned nil) {
    const unsigned allocated = nil == 0x1du
        ? Address(containers::AllocateSentinel_5e6e80())
        : Address(containers::OrderedTreeCopy::AllocateHead16());
    frame.Cell(base + 4u) = allocated;
    *reinterpret_cast<volatile unsigned char*>(allocated + nil) = 1;
    unsigned head = frame.Cell(base + 4u);
    Write(head + 4u, head);
    head = frame.Cell(base + 4u);
    Write(head, head);
    head = frame.Cell(base + 4u);
    Write(head + 8u, head);
    frame.Cell(base + 8u) = 0;
}

void Release(Frame& frame, unsigned base, bool paths, unsigned nextCredit) {
    unsigned head = frame.Cell(base + 4u);
    const unsigned first = Read(head);
    frame.CreditByte(nextCredit);
    if (paths) {
        CodeAt<ErasePaths>(0x005fa300u)(frame.At(base),
            reinterpret_cast<void**>(frame.At(0x40)), Pointer(first), Pointer(head));
    } else {
        CodeAt<EraseRoads>(0x005f2cd0u)(frame.At(base),
            reinterpret_cast<void**>(frame.At(0x40)), Pointer(first), Pointer(head));
    }
    head = frame.Cell(base + 4u);
    if (head != 0u) memory::FastMemFree(memory::kFastMem, Pointer(head),
                                      paths ? 0x20u : 0x10u, nullptr);
    frame.Cell(base + 4u) = 0;
    frame.Cell(base + 8u) = 0;
}

void StraightSquare(unsigned start, unsigned goal, volatile Word* result) {
    *result = std::bit_cast<unsigned>(RouteStraightSquare(
        static_cast<const float*>(Pointer(start)),static_cast<const float*>(Pointer(goal))));
}
void Span(unsigned words, volatile Word* out) {
    const float scale = *reinterpret_cast<const volatile Float*>(NFS_AT(data_008F5B50));
    *out = std::bit_cast<unsigned>(RouteSpan(std::bit_cast<int>(words),scale));
}
void Step(Frame& frame) {
    const float one = *reinterpret_cast<const volatile Float*>(NFS_AT(sharedUnitAndBaseInterface));
    const float floor = *reinterpret_cast<const volatile Float*>(NFS_AT(earlySharedFloat0p01));
    frame.Real(0x14)=RouteStep(frame.Real(0x104),frame.Real(0x2c),one,floor);
}
void AddStored(const volatile Word* first,const volatile Word* second,volatile Word* out) {
    const float a=std::bit_cast<float>(static_cast<unsigned>(*first));
    const float b=std::bit_cast<float>(static_cast<unsigned>(*second));
    *out=std::bit_cast<unsigned>(RouteStoredSum(a,b));
}
bool AddLap(Frame& frame,short segment) {
    const float step=frame.Real(0x14);
    const bool same=*reinterpret_cast<const volatile Half*>(frame.At(0x102))==segment;
    frame.Real(0x18)=RouteStoredSum(step,frame.Real(0x18));
    return same;
}

void PolicyArmed(volatile Word*) __attribute__((naked, noipa));
void PolicyArmed(volatile Word*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $12,%%esp\n\tmov 8(%%ebp),%%edx\n\tlea 0x74(%%edx),%%ecx\n\t"
                 "push $6\n\tmovl $0,0x3e4(%%edx)\n\tmovb $1,0xc8(%%edx)\n\t"
                 "movl $2,0xec(%%edx)\n\tcall %P[policy]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [policy] "i"(&world::WRoadNav::SetPathPolicy) : "memory");
}

struct DifferenceCall { unsigned words[7]; volatile Word* credit; };
void DifferenceArmed(DifferenceCall*) __attribute__((naked, noipa));
void DifferenceArmed(DifferenceCall*) {
    static_assert(offsetof(DifferenceCall, credit) == 28);
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $4,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
                 "push 24(%%eax)\n\tpush 20(%%eax)\n\tpush 16(%%eax)\n\t"
                 "push 12(%%eax)\n\tpush 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\t"
                 "mov 28(%%eax),%%edx\n\tmovb $3,(%%edx)\n\tcall %P[difference]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [difference] "i"(&SetDifference_5f6990) : "memory");
}

// Native keeps sum wide while gap is explicitly rounded to F32.
void BeginScale(unsigned shorter, unsigned longer, Frame& frame,
                unsigned& first, unsigned& head, long double& sum) {
    const auto* zero = reinterpret_cast<const volatile Float*>(NFS_AT(sharedFloatZero));
    unsigned resultFirst, resultHead;
    asm volatile("flds %[zero]\n\tflds (%[longer])\n\tmov %[headcell],%%edx\n\t"
                 "fsubs (%[shorter])\n\tmov (%%edx),%%eax\n\tfstps %[gap]\n\tfstpt %[sum]"
        : [gap] "=m"(frame.Cell(0x2c)), [sum] "=m"(sum),
          "=&a"(resultFirst), "=&d"(resultHead)
        : [zero] "m"(*zero), [longer] "r"(longer), [shorter] "r"(shorter),
          [headcell] "m"(frame.Cell(0x20)) : "st", "st(1)", "memory");
    first = resultFirst;
    head = resultHead;
}
void AddWeight(long double& sum,int weight) {
    const float scale=*reinterpret_cast<const volatile Float*>(NFS_AT(data_008F5B30));
    sum=RouteAddWeight(sum,weight,scale);
}
bool ScaleValue(long double sum,const volatile Word* gap,int& scale) {
    const float value=std::bit_cast<float>(static_cast<unsigned>(*gap));
    const float factor=*reinterpret_cast<const volatile Float*>(::nfs::math::FixedPoint16ScaleAddress());
    return RouteWeightScale(sum,value,factor,scale);
}
}  // namespace

struct RaceCheckpointPath::State {
    RaceStatus* const owner;
    volatile unsigned* const arguments;
    Frame frame;

    void CaptureRoads(int crossed) {
        for (int index = 0; index < crossed; ++index) {
            const unsigned route = Read(Address(frame.At(0x358)));
            const unsigned segment = *reinterpret_cast<const volatile unsigned short*>(route +
                static_cast<unsigned>(index) * 2u);
            const unsigned records = ::nfs::world::VolatileRoadNetwork().segments;
            const unsigned record = records + segment * 0x16u;
            if ((Byte(record + 0xau) & 1u) == 0u) {
                FindPlaceShort_5f2290(frame.At(0x20), frame.At(0x40),
                                      reinterpret_cast<const short*>(record + 6u));
            }
        }
    }

    void ApplyScale(unsigned shorter, unsigned longer) {
        Open(frame, 0x1c, 0xf);
        const unsigned sharedHead = frame.Cell(0x20);
        const unsigned hint = Read(sharedHead);
        const unsigned longerHead = Read(longer + 8u);
        const unsigned longerFirst = Read(longerHead);
        const unsigned shorterHead = Read(shorter + 8u);
        const unsigned shorterFirst = Read(shorterHead);
        DifferenceCall call{{Address(frame.At(0x6c)), shorterFirst, shorterHead,
                              longerFirst, longerHead, Address(frame.At(0x1c)), hint},
                             &frame.Cell(0x3e4)};
        DifferenceArmed(&call);
        unsigned first, head;
        long double sum;
        BeginScale(shorter, longer, frame, first, head, sum);
        if (first != head) {
            unsigned node = first;
            const unsigned heldTable = ::nfs::world::VolatileRoadNetwork().roads;
            do {
                const int road = SignedWord(node + 0xcu);
                const unsigned weight = *reinterpret_cast<const volatile unsigned short*>(
                    heldTable + static_cast<unsigned>(road) * 8u + 2u);
                frame.Cell(0x40) = weight;
                AddWeight(sum, Signed(frame.Cell(0x40)));
                node = Next<0xf>(node);
            } while (node != head);
            int scale;
            if (ScaleValue(sum, &frame.Cell(0x2c), scale)) {
                node = first;
                unsigned table = heldTable;
                for (;;) {
                    const int road = SignedWord(node + 0xcu);
                    *reinterpret_cast<volatile unsigned short*>(
                        table + static_cast<unsigned>(road) * 8u) = static_cast<unsigned short>(scale);
                    node = Next<0xf>(node);
                    const unsigned freshHead = frame.Cell(0x20);
                    if (node == freshHead) break;
                    table = ::nfs::world::VolatileRoadNetwork().roads;
                }
            }
        }
        Release(frame, 0x1c, false, 1);
    }
};

void RaceCheckpointPath::Run(void* payload) {
    auto& state = *static_cast<State*>(payload);
    auto& frame = state.frame;
    frame.Cell(0x48) = Address(state.owner);
    sweep13::Constructor_77b9e0(frame.At(0x74));
    PolicyArmed(frame.words);
    const unsigned race = Read(Address(state.owner) + 0x1968u);
    RefreshParameters(race);

    const unsigned points = state.arguments[0];
    const unsigned fromOffset = state.arguments[2] << 4;
    const unsigned toOffset = state.arguments[3] << 4;
    const unsigned start = points + fromOffset;
    const unsigned goal = points + toOffset;
    frame.Cell(0x40) = goal;
    StraightSquare(start, goal, &frame.Cell(0x18));
    const long double root = math::SquareRootRaw(
        std::bit_cast<float>(static_cast<unsigned>(frame.Cell(0x18))));
    const unsigned headings = state.arguments[1];
    frame.Real(0x30) = root;
    const unsigned startHeading = headings + fromOffset;
    world::WRoadNav::InitializeAtPoint(
        reinterpret_cast<world::WRoadNav*>(frame.At(0x74)), start, startHeading, 1, 0x3f800000u);
    if (Byte(Address(frame.At(0xc4))) == 0u) {
        const unsigned savedOwner = frame.Cell(0x48);
        const unsigned freshRace = Read(savedOwner + 0x1968u);
        *reinterpret_cast<volatile unsigned char*>(savedOwner + 0x4549u) = 1;
        RefreshParameters(freshRace);
    } else {
        const unsigned freshTo = state.arguments[3];
        const unsigned freshFrom = state.arguments[2];
        frame.Cell(0x18) = 0;
        if (freshFrom == freshTo) {
            const unsigned rawSegment =
                *reinterpret_cast<const volatile UnalignedWord*>(frame.At(0x102));
            const short segment = std::bit_cast<short>(static_cast<unsigned short>(rawSegment));
            const unsigned records = ::nfs::world::VolatileRoadNetwork().segments;
            const unsigned words = *reinterpret_cast<const volatile unsigned short*>(
                records + static_cast<unsigned>(static_cast<int>(segment)) * 0x16u + 4u);
            frame.Cell(0x14) = words;
            Span(frame.Cell(0x14), &frame.Cell(0x2c));
            do {
                Step(frame);
                const unsigned step = frame.Cell(0x14);
                CodeAt<Advance>(0x0077bba0u)(frame.At(0x74), step, Pointer(startHeading), 0);
                // The callback can write the step and lap homes.
                if (!AddLap(frame, segment)) break;
            } while (true);
        }
        Open(frame, 0x34, 0x1d);
        const unsigned network = ::nfs::world::VolatileRoadNetwork().bookkeeping;
        const unsigned heldGoal = frame.Cell(0x40);
        for (unsigned offset = 0x4c; offset != 0x68; offset += 4u)
            frame.Cell(offset) = 0x01010101u;
        frame.CreditByte(1);
        frame.Cell(0x14) = network;
        frame.Cell(0x68) = 0x01010101u;
        *reinterpret_cast<volatile unsigned char*>(frame.At(0x13)) = 1;
        frame.Cell(0x2c) = headings + toOffset;
        unsigned count;
        for (;;) {
            const unsigned goalHeading = frame.Cell(0x2c);
            frame.Cell(0x354) = 0;
            frame.Cell(0xec) = 2;
            world::WRoadNav::FindPathNow(reinterpret_cast<world::WRoadNav*>(frame.At(0x74)),
                Pointer(heldGoal), reinterpret_cast<const float*>(goalHeading),
                reinterpret_cast<const unsigned char*>(frame.At(0x4c)));
            if (frame.Cell(0xec) != 3u) {
                count = Byte(Address(frame.At(0x13))) != 0 ? frame.Cell(0x3c) : 0u;
                break;
            }
            // The accepted STDCALL1 policy does not consume native held ECX.
            world::RoadNetwork::MarkRacePath(reinterpret_cast<world::WRoadNav*>(frame.At(0x74)));
            frame.Real(0x30) = reinterpret_cast<world::WRoadNav*>(frame.At(0x74))->GetPathDistanceRemaining();
            const unsigned char shortcut = ai::FirstMarkedSlot_765350(frame.At(0x74));
            const unsigned char last = shortcut == 0xffu;
            *reinterpret_cast<volatile unsigned char*>(frame.At(0x13)) = last;
            if (last == 0) *reinterpret_cast<volatile unsigned char*>(frame.At(0x4c + shortcut)) = last;
            Open(frame, 0x20, 0xf);
            frame.Cell(0x1c) = frame.Cell(0x30);
            const unsigned crossed = frame.Cell(0x354);
            frame.CreditByte(2);
            state.CaptureRoads(Signed(crossed));
            FindPlaceFloat_5f96e0(frame.At(0x34), frame.At(0x6c),
                                  reinterpret_cast<const float*>(frame.At(0x1c)));
            Release(frame, 0x20, false, 1);
            if (last != 0) {
                count = frame.Cell(0x3c);
                break;
            }
        }
        AddStored(&frame.Cell(0x18), &frame.Cell(0x30), &frame.Cell(0x30));
        frame.Cell(0x14) = count;
        if (count == 0u) {
            const unsigned savedOwner = frame.Cell(0x48);
            *reinterpret_cast<volatile unsigned char*>(savedOwner + 0x4549u) = 1;
        } else if (Signed(count) > 1) {
            const unsigned head = frame.Cell(0x38);
            unsigned out = 0x35c;
            for (unsigned node = Read(head); node != head; node = Next<0x1d>(node)) {
                frame.Cell(out) = node + 0xcu;
                out += 4u;
            }
            frame.Cell(0x18) = 1;
            for (;;) {
                const unsigned index = frame.Cell(0x18);
                if (Signed(index) >= Signed(frame.Cell(0x14))) break;
                const unsigned shorter = frame.Cell(0x358 + index * 4u);
                const unsigned longer = frame.Cell(0x35c + index * 4u);
                state.ApplyScale(shorter, longer);
                const unsigned next = frame.Cell(0x18) + 1u;
                const unsigned freshCount = frame.Cell(0x14);
                frame.Cell(0x18) = next;
                if (Signed(next) >= Signed(freshCount)) break;
            }
        }
        Release(frame, 0x34, true, 0);
    }
    frame.Cell(0x3e4) = ~0u;
    sweep13::Destructor_76e220(frame.At(0x74));
}

void RaceCheckpointPath::Unwind(void* payload) {
    auto& frame = static_cast<State*>(payload)->frame;
    for (;;) {
        const unsigned credit = frame.Cell(0x3e4);
        if (credit == 3u) {
            frame.Cell(0x3e4) = 1;
            CodeAt<TidyRoads>(0x005f6df0u)(frame.At(0x1c));
        } else if (credit == 2u) {
            frame.Cell(0x3e4) = 1;
            ClearTree_5f7d40<4>(frame.At(0x1c));
        } else if (credit == 1u) {
            frame.Cell(0x3e4) = 0;
            containers::DestroyTree_5fa8e0(
                reinterpret_cast<containers::OrderedTreeStorage*>(frame.At(0x34)));
        } else if (credit == 0u) {
            frame.Cell(0x3e4) = ~0u;
            sweep13::Destructor_76e220(frame.At(0x74));
        } else return;
    }
}
float RaceCheckpointPath::Incoming(RaceStatus* owner, volatile unsigned* arguments,
                                  volatile unsigned* nativeFrame) {
    State state{owner, arguments, Frame{nativeFrame}};
    platform::RunWithRuntimeCleanup(Run, Unwind, &state);
    return std::bit_cast<float>(static_cast<unsigned>(state.frame.Cell(0x30)));
}
float RaceCheckpointPath::Measure(RaceStatus* owner, const void* points, const void* headings,
                                 unsigned from, unsigned to) {
    volatile unsigned arguments[4]{Address(points), Address(headings), from, to};
    volatile unsigned frame[0x3e8 / 4];
    frame[0x3e4 / 4] = ~0u;
    return Incoming(owner, arguments, frame);
}
float NFS_THISCALL RaceCheckpointPath::MeasureEntry(
        RaceStatus*, const void*, const void*, unsigned, unsigned) {
    asm volatile("sub $0x3e8,%%esp\n\t.cfi_adjust_cfa_offset 0x3e8\n\t"
                 "movl $-1,0x3e4(%%esp)\n\tmov %%esp,%%edx\n\tlea 0x3ec(%%esp),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $0x3f4,%%esp\n\t.cfi_adjust_cfa_offset -0x3f4\n\tret $16"
        : : [body] "i"(&Incoming) : "memory");
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005fe840, nfs::race::RaceCheckpointPath::MeasureEntry);
NFS_DIAGNOSTIC_CODE(0x005fe840, nfs::race::RaceCheckpointPath::MeasureEntry);
