#include "game/world/collision/wcollisiontrilist.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

// Accepted element teardown. Its record and allocation algorithms are unchanged.
namespace nfs::sweep13 { void NFS_THISCALL WCollisionTriList_clear_all(void*); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using ReserveRecords = void NFS_THISCALL(void*, unsigned);
using RegisterList = void NFS_THISCALL(void*, void*);
using AppendRecord = void NFS_THISCALL(void*, void*);
using ReleaseStorage = void NFS_THISCALL(void*);

volatile Word& Cell(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
struct __attribute__((may_alias)) TriangleArguments {
    void* volatile triangle;
};
static_assert(sizeof(TriangleArguments) == 4);
static_assert(offsetof(TriangleArguments, triangle) == 0);

// A word read at +4 precedes the selected bound. Size and capacity perform
// separate reads of +4, matching the two native signed /24 calculations.
int RecordCount(void* list, unsigned boundOffset) {
    const unsigned first = Cell(list, 4);
    if (first == 0) return 0;
    const unsigned bound = Cell(list, boundOffset);
    return static_cast<int>(bound - first) / 24;
}
}  // namespace

struct WCollisionTriList::TriangleAddition {
    WCollisionTriList* owner;
    TriangleArguments& original;

    void* CurrentList() const {
        return reinterpret_cast<void*>(Cell(owner, 0x10));
    }
    void* CurrentSlot() const {
        return reinterpret_cast<unsigned char*>(owner) + 0x10;
    }
    bool NeedsList() const {
        void* const list = CurrentList();
        if (list == nullptr) return true;
        const int size = RecordCount(list, 8);
        const int capacity = RecordCount(list, 12);
        return size == capacity;
    }
    __attribute__((force_align_arg_pointer))
    void OpenAndRegisterList() {
        void* const fresh = memory::FastMem::Global().Allocate(0x10, nullptr);
        if (fresh != nullptr) {
            // The first word is not initialized by this operation.
            Cell(fresh, 4) = 0;
            Cell(fresh, 8) = 0;
            Cell(fresh, 12) = 0;
        }
        Cell(owner, 0x10) = reinterpret_cast<unsigned>(fresh);
        CodeAt<ReserveRecords>(0x0077fbb0u)(fresh, 21u);
        // Register receives the real +10 slot, so callbacks can replace it.
        CodeAt<RegisterList>(0x00782250u)(owner, CurrentSlot());
    }
    __attribute__((force_align_arg_pointer))
    void AppendTriangle() {
        // Native7873FE reads genuine S+4 after allocation/reserve/register.
        void* triangle = original.triangle;
        asm volatile("" : "+r"(triangle) : : "memory");
        void* const current = CurrentList();
        CodeAt<AppendRecord>(0x007821c0u)(current, triangle);
    }
};

struct WCollisionTriList::Destruction {
    WCollisionTriList* owner;
    volatile bool armed = false;

    __attribute__((force_align_arg_pointer))
    void ReleaseWordStorage() {
        const unsigned first = Cell(owner, 4);
        bool allocated = first != 0;
        // Native782999/9C samples/tests +4 before removing its only EH credit.
        asm volatile("" : "+q"(allocated) : : "memory");
        armed = false;
        asm volatile("" : : : "memory");
        if (allocated) {
            const unsigned bytes = (Cell(owner, 12) - first) & ~3u;
            memory::FastMem::Global().Free(reinterpret_cast<void*>(first), bytes, nullptr);
        }
        Cell(owner, 4) = 0;
        Cell(owner, 8) = 0;
        Cell(owner, 12) = 0;
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& destruction = *static_cast<Destruction*>(payload);
        destruction.armed = true;
        sweep13::WCollisionTriList_clear_all(destruction.owner);
        destruction.ReleaseWordStorage();
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& destruction = *static_cast<Destruction*>(payload);
        if (destruction.armed) {
            destruction.armed = false;
            asm volatile("" : : : "memory");
            // Own action881FF0 passes the saved owner to this distinct
            // accepted vector cleanup, not to normal ClearAll/Free stages.
            CodeAt<ReleaseStorage>(0x0077d1f0u)(destruction.owner);
        }
    }
};

__attribute__((noipa, force_align_arg_pointer))
void WCollisionTriList::AddBorrowed(void* owner, void* original) {
    asm volatile("" : "+r"(owner) : : "memory");
    TriangleAddition addition{static_cast<WCollisionTriList*>(owner),
                              *static_cast<TriangleArguments*>(original)};
    if (addition.NeedsList()) addition.OpenAndRegisterList();
    addition.AppendTriangle();
}

// The original allocation frame stays at state-1 for this entire body; it
// never owns a cleanup credit. Exceptions propagate through ordinary frames.
__attribute__((naked)) void NFS_THISCALL
WCollisionTriList::AddTriangle(void*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&AddBorrowed) : "memory");
}

__attribute__((force_align_arg_pointer)) void NFS_THISCALL
WCollisionTriList::Destroy(void* self) {
    Destruction destruction{static_cast<WCollisionTriList*>(self)};
    platform::RunWithRuntimeCleanup(&Destruction::Run, &Destruction::Unwind, &destruction);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00782970, nfs::world::WCollisionTriList::Destroy);
NFS_DIAGNOSTIC_CODE(0x00782970, nfs::world::WCollisionTriList::Destroy);
NFS_BIND_CODE(0x00787350, nfs::world::WCollisionTriList::AddTriangle);
NFS_DIAGNOSTIC_CODE(0x00787350, nfs::world::WCollisionTriList::AddTriangle);
