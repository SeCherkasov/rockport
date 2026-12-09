#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/runtime/original_data/objects.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/thread_exception_handlers.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"

#include <cstddef>
#include <cstdint>

namespace nfs::array {
namespace {
using ElementCallback = ElementLifetimeCallback;

void UnwindElements(void* end, unsigned width, int count, ElementCallback* destroy);

struct DestructionCells {
    void* cursor;
    unsigned width;
    int count;
    ElementCallback* destroy;
};

static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4 && sizeof(int) == 4);
static_assert(sizeof(DestructionCells) == 16);
static_assert(offsetof(DestructionCells, destroy) == 12);

struct ElementConstruction {
    void* volatile cursor;
    unsigned width;
    int count;
    ElementCallback* construct;
    ElementCallback* destroy;
    volatile int completed = 0;
    volatile bool finished = false;

    bool HasNext() const {
        return completed < count;
    }

    void ConstructNext() {
        construct(cursor);
        const std::uintptr_t current = reinterpret_cast<std::uintptr_t>(cursor);
        cursor = reinterpret_cast<void*>(current + width);
        completed = completed + 1;
    }

    void UnwindConstructed() {
        if (!finished) {
            UnwindElements(cursor, width, completed, destroy);
        }
    }

    static void Construct(void* payload) {
        auto& run = *static_cast<ElementConstruction*>(payload);
        while (run.HasNext()) {
            run.ConstructNext();
        }
        run.finished = true;
    }

    static void Cleanup(void* payload) {
        static_cast<ElementConstruction*>(payload)->UnwindConstructed();
    }
};

struct ElementDestruction {
    volatile DestructionCells* cells;
    volatile bool finished = false;

    void PrepareEnd() {
        const unsigned width = cells->width;
        const unsigned count = static_cast<unsigned>(cells->count);
        const std::uintptr_t first = reinterpret_cast<std::uintptr_t>(cells->cursor);
        // Native IMUL/ADD retain only the low 32 bits.
        cells->cursor = reinterpret_cast<void*>(first + width * count);
    }

    bool DestroyNext() {
        const unsigned remaining = static_cast<unsigned>(cells->count) - 1u;
        cells->count = static_cast<int>(remaining);
        if ((remaining & 0x80000000u) != 0u) {
            return false;
        }

        const std::uintptr_t cursor = reinterpret_cast<std::uintptr_t>(cells->cursor);
        const unsigned width = cells->width;
        cells->cursor = reinterpret_cast<void*>(cursor - width);
        void* const element = cells->cursor;
        ElementCallback* const destroy = cells->destroy;
        destroy(element);
        return true;
    }

    void UnwindRemaining() {
        if (finished) {
            return;
        }
        // The failing element has already been excluded from count/cursor.
        // Keep the native finally's physical-cell read order.
        ElementCallback* const destroy = cells->destroy;
        const int count = cells->count;
        const unsigned width = cells->width;
        void* const end = cells->cursor;
        UnwindElements(end, width, count, destroy);
    }

    static void Destroy(void* payload) {
        auto& run = *static_cast<ElementDestruction*>(payload);
        while (run.DestroyNext()) {
        }
        run.finished = true;
    }

    static void Cleanup(void* payload) {
        static_cast<ElementDestruction*>(payload)->UnwindRemaining();
    }
};

void DestroyFromFirst(volatile DestructionCells* cells) {
    ElementDestruction run{cells};
    // Publish the one-past cursor before activating the cleanup scope.
    run.PrepareEnd();
    platform::RunWithRuntimeCleanup(
        ElementDestruction::Destroy, ElementDestruction::Cleanup, &run);
}

void UnwindFromEnd(volatile DestructionCells* cells) {
    // A second exception is filtered without restarting the failing run.
    ElementDestruction run{cells};
    platform::RunWithRuntimeExceptionFilter(ElementDestruction::Destroy,
        runtime::ThreadExceptionHandlers::FilterUnhandled, &run);
}

void UnwindElements(void* end, unsigned width, int count, ElementCallback* destroy) {
    DestructionCells cells{end, width, count, destroy};
    UnwindFromEnd(&cells);
}
}

void DestroyElements(void* storage, unsigned width, int count, ElementCallback* destroy) {
    DestructionCells cells{storage, width, count, destroy};
    DestroyFromFirst(&cells);
}

void ConstructElements(void* storage, unsigned width, int count,
                       ElementCallback* construct, ElementCallback* destroy) {
    ElementConstruction run{storage, width, count, construct, destroy};
    platform::RunWithRuntimeCleanup(
        ElementConstruction::Construct, ElementConstruction::Cleanup, &run);
}

__attribute__((naked, noipa)) void NFS_THISCALL LeaveElementUninitialized(void*) {
    // Native scratch constructors also mirror the storage in EAX.
    asm volatile("movl %%ecx, %%eax\n\tret" ::: "eax");
}

void NFS_STDCALL ForEachStridedElement(void* storage, unsigned width, int count,
                                      ElementLifetimeCallback* callback) {
    auto cursor = reinterpret_cast<std::uintptr_t>(storage);
    for (int i = 0; i < count; ++i, cursor += width) {
        callback(reinterpret_cast<void*>(cursor));
    }
}

}  // namespace nfs::array

namespace nfs::array {

namespace {
// Both native element callbacks leave storage untouched; only this
// initializer and the registered teardown refer to the array.
void NFS_THISCALL ConstructReservedStartupElement(void*) {}
void NFS_THISCALL DestroyReservedStartupElement(void*) {}

void DestroyReservedStartupArray() {
    ::nfs::array::DestroyElements(
        reinterpret_cast<void*>(NFS_AT(bss_009B3550)), 0xa4u, 1,
        DestroyReservedStartupElement);
}
}  // namespace

// Native startup slot 0x0088C5F0 constructs the array before registering cleanup.
int InitializeReservedStartupArray() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(NFS_AT(bss_009B3550)), 0xa4u, 1,
        ConstructReservedStartupElement, DestroyReservedStartupElement);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyReservedStartupArray);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0088c5f0, nfs::array::InitializeReservedStartupArray);
NFS_DIAGNOSTIC_CODE(0x0088c5f0, nfs::array::InitializeReservedStartupArray);
NFS_BIND_CODE(0x00404db0, nfs::array::ForEachStridedElement);
NFS_DIAGNOSTIC_CODE(0x00404db0, nfs::array::ForEachStridedElement);
