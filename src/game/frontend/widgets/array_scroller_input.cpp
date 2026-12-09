#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/array_scroller.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL FindEntry_5b1df0(void*, unsigned);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

template <class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

using RawWord __attribute__((may_alias)) = unsigned;
unsigned Word(const float& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}

using Inside = bool(unsigned, unsigned, void*);
using NodeAt = void* NFS_THISCALL(void*, int);
}  // namespace

void ArrayScroller::Update() {
    UpdateWithReply();
}

__attribute__((noipa)) unsigned ArrayScroller::UpdateWithReply() {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    float first;
    float second;
    ::nfs::frontend::FrontendCursor::ReadPosition(&first, &second);

    for (int index = 0;
         index < Count(&rows, nullptr);
         index = Add(index, 1)) {
        // The hit box of this row. The original lets it stay null and reads
        // its key all the same; the barrier keeps that read where it stands.
        void* const box = Datum(&rows, index);

        void* const rowRing = &data;
        const int rowIndex = Add(fields->firstVisible, index);
        if (rowIndex >= Count(rowRing, nullptr)) {
            continue;
        }
        void* const node = CodeAt<NodeAt>(0x0045d380u)(rowRing, rowIndex);
        if (node == nullptr) {
            continue;
        }
        void* const row =
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) - 4u);
        if (row == nullptr) {
            continue;
        }

        const unsigned key = Field<unsigned>(Opaque(box), 0xc);
        void* const packageNode = fields->packageNode;
        void* const entry = FindEntry_5b1df0(packageNode, key);
        if (entry == nullptr) {
            continue;
        }
        if ((Field<unsigned char>(entry, 0xc) & 1u) == 0u) {
            continue;
        }

        unsigned what;
        if (fields->activateOnPress == 0u) {
            if (fields->selected != row) {
                SelectDatum(row, static_cast<unsigned>(fields->firstVisible));
            }
            what = fields->activationMessage;
            if (what == 0u ||
                input::CursorState::Published().buttons[0].pressed == 0u) {
                continue;
            }
        } else {
            if (input::CursorState::Published().buttons[0].pressed == 0u) {
                continue;
            }
            if (fields->selected != row) {
                SelectDatum(row, static_cast<unsigned>(fields->firstVisible));
                continue;
            }
            what = fields->activationMessage;
            if (what == 0u) {
                continue;
            }
        }

        void* const package = fields->packageName;
        void* const shell = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
        PostScreenEvent(
            shell, reinterpret_cast<void*>(what),
            static_cast<const char*>(package), 0xff);
    }

    if (fields->region != nullptr) {
        float across;
        float down;
        ::nfs::frontend::FrontendCursor::ReadPosition(&across, &down);

        void* const region = fields->region;
        const unsigned downWord = Word(down);
        const unsigned acrossWord = Word(across);
        if (CodeAt<Inside>(0x0054e760u)(acrossWord, downWord, region)) {
            float wheel;
            FrontendCursor::ReadWheel(&wheel);

            if (wheel > ReadGlobal<float>(NFS_AT(sharedFloatZero))) {
                ScrollWindow(-1);
                void* const package = fields->packageName;
                void* const shell = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
                ScreenEventQueue::QueueWithDefaultCommand(
                    reinterpret_cast<const ScreenPackageStack*>(shell), 0x00000704u,
                    static_cast<const char*>(static_cast<const void*>(package)), 0);
            } else if (wheel < ReadGlobal<float>(NFS_AT(sharedFloatZero))) {
                ScrollWindow(1);
                void* const package = fields->packageName;
                void* const shell = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
                ScreenEventQueue::QueueWithDefaultCommand(
                    reinterpret_cast<const ScreenPackageStack*>(shell), 0x00148cd7u,
                    static_cast<const char*>(static_cast<const void*>(package)), 0);
            }
        }
    }

    scrollbar.UpdatePointer();

    // 0x2711 means "nothing was asked"; 0x2710 and 0xFFFFD8F0 are a whole
    // page each way, and anything else is that many rows.
    int asked = fields->scrollbar.pendingMove;
    if (asked != 0x2711) {
        if (asked == 0x2710) {
            asked = fields->visibleCount;
        } else if (asked == static_cast<int>(0xffffd8f0u)) {
            asked = Subtract(0, fields->visibleCount);
        }

        const int direction = asked >= 0 ? 1 : -1;
        int left = asked >= 0 ? asked : Subtract(0, asked);
        if (left > 0) {
            do {
                ScrollWindow(direction);
                left = Subtract(left, 1);
            } while (left != 0);
        }
    }

    const int slack = fields->visibleCount;
    void* const rowRing = &data;
    const int firstHeight = fields->columnStride;
    const int lastRow = Add(Divide(Subtract(Count(rowRing), 1), firstHeight), 1);

    const int height = fields->columnStride;
    const int anchorRow = Add(Divide(fields->firstVisible, height), 1);

    void* const attached = fields->selected;
    void* const upto =
        attached != nullptr ? static_cast<unsigned char*>(attached) + 4
                            : nullptr;
    const int cursorRow =
        Add(Divide(Subtract(Count(rowRing, upto), 1), height), 1);

    scrollbar.Update(slack, lastRow, anchorRow, cursorRow);

    return RefreshSlotRegisters(this);
}

void ArrayScroller::HandleMessage(unsigned message, void* payload,
                                  unsigned third, unsigned fourth) {
    // The subject API discards the physical reply from the same native driver.
    DispatchStorage(this, message, payload, third, fourth);
}

unsigned ArrayScroller::DispatchBorrowed(
    ArrayScroller* owner, const volatile unsigned* messageCell,
    void* const volatile* payloadCell, const volatile unsigned* thirdCell,
    const volatile unsigned* fourthCell, unsigned incomingReply) {
    const unsigned message = *messageCell;
    void* const listener = static_cast<volatile ArrayScroller*>(owner)->selected;
    unsigned reply = incomingReply;
    if (listener != nullptr) {
        // Native holds the table between the fourth and third input reads.
        const unsigned fourth = *fourthCell;
        void* const table = Field<void*>(listener, 0);
        const unsigned third = *thirdCell;
        void* const payload = *payloadCell;
        using RawReply = unsigned NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned);
        auto* const listen = reinterpret_cast<RawReply*>(Field<void*>(table, 4));
        reply = listen(listener, message, payload, third, fourth);
    }
    switch (message) {
        case 0x72619778u:
            return ScrollVerticalStorage(owner, -1);
        case 0x911c0a4bu:
            return ScrollVerticalStorage(owner, 1);
        case 0x9120409eu:
            return ScrollHorizontalStorage(owner, 0xffffffffu);
        case 0x9803f6e2u:
            return owner->UpdateWithReply();
        case 0xb5971bf1u:
            return ScrollHorizontalStorage(owner, 1u);
        default:
            return reply;
    }
}

unsigned NFS_THISCALL ArrayScroller::DispatchStorage(
    ArrayScroller*, unsigned, void*, unsigned, unsigned) {
    // C++ has no parameter for incoming EAX. Capture it before any prologue,
    // and pass the actual native S4/S8/S12/S16 addresses to the C++ operation.
    asm volatile(
        "movl %%esp, %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 16(%%edx), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 12(%%edx), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%edx), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 4(%%edx), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $24, %%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "ret $16"
        :: "i"(&ArrayScroller::DispatchBorrowed));
    __builtin_unreachable();
}

unsigned NFS_THISCALL ArrayScroller::DispatchFromOwner(
    void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("addl $0x2c,%%ecx\n\tjmp %P0" :: "i"(&DispatchStorage));
    __builtin_unreachable();
}

unsigned NFS_THISCALL ArrayScroller::DispatchFromBinding(
    ArrayScroller*, unsigned, void*, unsigned, unsigned) {
    // The subtract/add in the original two entries cancel. A tail dispatch
    // retains both the four incoming words and EAX used by DispatchStorage.
    asm volatile("jmp %P0" :: "i"(&DispatchStorage));
    __builtin_unreachable();
}

unsigned NFS_THISCALL ArrayScroller::UpdateStorage(ArrayScroller* owner) {
    return owner->UpdateWithReply();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00593600, nfs::frontend::ArrayScroller::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x00593600, nfs::frontend::ArrayScroller::UpdateStorage);
NFS_BIND_CODE(0x0052a6f0, nfs::frontend::ArrayScroller::DispatchFromBinding);
NFS_DIAGNOSTIC_CODE(0x0052a6f0, nfs::frontend::ArrayScroller::DispatchFromBinding);
NFS_BIND_CODE(0x005a58b0, nfs::frontend::ArrayScroller::DispatchFromOwner);
NFS_DIAGNOSTIC_CODE(0x005a58b0, nfs::frontend::ArrayScroller::DispatchFromOwner);
NFS_BIND_CODE(0x005a5810, nfs::frontend::ArrayScroller::DispatchStorage);
NFS_DIAGNOSTIC_CODE(0x005a5810, nfs::frontend::ArrayScroller::DispatchStorage);
