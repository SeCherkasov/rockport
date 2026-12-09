#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/input/frontend_cursor.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
void NFS_THISCALL Select_5929d0(void* self, void* slot);
}  // namespace nfs::frontend
namespace nfs::math {
bool PointInsideSpannedBox(float x, float y, const float* corner, const float* span);
}  // namespace nfs::math



// 0x005A5540, 586 bytes, thiscall, bare `ret` -- `this` in ecx (`mov esi,ecx`
// at 0x005A5551) and no stack words. Thirteen callers, and every one of them
// returns straight after the call.
//
// The frame is aligned (`and esp,0xfffffff8` at 0x005A5543), which is why the
// body keeps its own base in ebp. Nothing here depends on that.
//
// It answers nothing. Each of the four tails leaves in eax whatever the call
// under it left -- 0x0059B830, 0x0059B7F0, 0x0059B470, or the stale byte the
// `test al,al` at 0x005A575F read -- and there is no path on which those
// agree. The callers forward that word, but the original never computed one.
//
// The pointer is read twice: 0x00515960 fills the two axes and 0x00515990 the
// wheel. Then:
//
//   0x005A5576 -- the pointer against the box at +0x90 (corner) and +0x98
//     (span). Missing it skips everything down to 0x005A570A.
//   0x005A559F -- `test ah,0x41` with `jne`: the jump is taken unless the
//     wheel is strictly above zero, so the fall-through is `wheel > 0` and
//     the cursor steps back one.
//   0x005A55C6 -- `test ah,0x5` with `jp`: greater, equal and unordered all
//     leave an even number of the two bits set and take the jump, so the
//     fall-through is `wheel < 0` alone and the cursor steps on one.
//     A zero wheel and a NaN do neither.
//
// Then two lists are walked in step: the rows at +0x8 from their first node,
// and the entries at +0x10 from the node parked at +0x28. Both are MSVC
// lists, so a node is its link less four and the head's own link address is
// the sentinel; the null tests around each subtraction are what the inlined
// helper left behind and are kept. Running either list out ends the walk.
//
// An entry whose byte +0x14 is clear is skipped without a test. Otherwise the
// row's +0x18/+0x1C and +0x20/+0x24 are copied into two pairs on the frame --
// as words, the way the original copies them -- and the same box test is
// asked again.
//
// On a hit the byte +0xAC picks which of two nearly identical arms runs. Both
// make the row current through 0x005929D0 when it is not the one that was
// current at 0x005A55F8, both need the byte at 0x00987F71 up and the key at
// +0xA8 set, and both end in the same emit. They differ in the order: with
// +0xAC clear the row is made current first and the emit may still follow;
// with it set, making the row current is instead of the emit.
//
// The tail always steps the drag at +0x34 and then reads +0x8C: 10001 asks
// the scroll arrows to catch up, 10000 and -10000 have a call each, and any
// other value is handed to 0x0059B470 as the step.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The widget host every emit goes to.
constexpr auto kHost = NFS_DATA_LOCATION(publishedFrontendController);

// 0x00515960: cdecl, two out pointers. Ours:
// FrontendCursor::ReadPosition.
// 0x00515990: cdecl, one out pointer, and it answers it. Ours:
// FrontendCursor::ReadWheel.
// 0x005158B0: cdecl, four stack words. Ours:
// nfs::math::PointInsideSpannedBox.
using InsideFn = bool(float x, float y, const float* corner,
                      const float* span);
// 0x0059B470: thiscall, one stack word, `ret 0x4`. Still the original's.
using StepFn = void* NFS_THISCALL(void* self, unsigned delta);
// 0x005929D0: thiscall, one stack word, `ret 0x4`. Still the original's.
using MakeCurrentFn = void NFS_THISCALL(void* self, void* node);
// 0x0059B830 and 0x0059B7F0: thiscall, no stack words, bare `ret`. Still the
// original's.
using EdgeFn = void NFS_THISCALL(void* self);
// 0x00586CA0: thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::IndexOf_586ca0.
using IndexFn = unsigned NFS_THISCALL(void* self, const void* wanted);

// A node is its link less four, and a null link stays a null.
__attribute__((always_inline)) inline void* NodeOf(void* link) {
    if (link == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(link) - 4;
}

}  // namespace

void NFS_THISCALL StepListPointer_5a5540(void* self) {
    float across = 0.0f;
    float down = 0.0f;
    ::nfs::frontend::FrontendCursor::ReadPosition(&across, &down);

    if (::nfs::Named<InsideFn>(&::nfs::math::PointInsideSpannedBox)(
            across, down, &At<float>(self, 0x90), &At<float>(self, 0x98))) {
        float wheel = 0.0f;
        ::nfs::frontend::FrontendCursor::ReadWheel(&wheel);

        if (wheel > 0.0f) {
            ::nfs::CodeAt<StepFn>(0x0059b470u)(self, 0xffffffffu);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kHost))),
                0x704u, At<const char*>(self, 0x4), 0);
        } else if (wheel < 0.0f) {
            ::nfs::CodeAt<StepFn>(0x0059b470u)(self, 0x1u);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kHost))),
                0x148cd7u, At<const char*>(self, 0x4), 0);
        }

        // 0x005A55EA: an empty entry list ends it here.
        if (At<void*>(self, 0x10) != &At<unsigned char>(self, 0x10)) {
            void* const wasCurrent = At<void*>(self, 0x2c);
            void* entry = At<void*>(self, 0x28);
            void* link = At<void*>(self, 0x8);

            void* const rowEnd = NodeOf(&At<unsigned char>(self, 0x8));
            void* const entryEnd = NodeOf(&At<unsigned char>(self, 0x10));

            for (;;) {
                void* const row = NodeOf(link);
                if (row == rowEnd || entry == entryEnd) {
                    break;
                }

                bool hit = false;
                if (At<unsigned char>(entry, 0x14) != 0u) {
                    float corner[2];
                    float span[2];
                    ::nfs::StoreWord(corner, 0x0, At<unsigned>(row, 0x18));
                    ::nfs::StoreWord(corner, 0x4, At<unsigned>(row, 0x1c));
                    ::nfs::StoreWord(span, 0x0, At<unsigned>(row, 0x20));
                    ::nfs::StoreWord(span, 0x4, At<unsigned>(row, 0x24));
                    hit = ::nfs::Named<InsideFn>(&::nfs::math::PointInsideSpannedBox)(across, down,
                                                               corner, span);
                }

                if (hit) {
                    if (At<unsigned char>(self, 0xac) == 0u) {
                        // 0x005A569B.
                        if (wasCurrent != row) {
                            ::nfs::Named<MakeCurrentFn>(&::nfs::frontend::Select_5929d0)(self,
                                                                          row);
                        }
                        void* const key = At<void*>(self, 0xa8);
                        if (key != nullptr && input::CursorState::Global().buttons[0].pressed != 0u) {
                            PostScreenEvent(
                                Global<void*>(NFS_LOCATION_ADDRESS(kHost)), key,
                                At<const char*>(self, 0x4), 0xff);
                        }
                    } else if (input::CursorState::Global().buttons[0].pressed != 0u) {
                        // 0x005A56D2.
                        if (wasCurrent != row) {
                            ::nfs::Named<MakeCurrentFn>(&::nfs::frontend::Select_5929d0)(self,
                                                                          row);
                        } else {
                            void* const key = At<void*>(self, 0xa8);
                            if (key != nullptr) {
                                PostScreenEvent(
                                    Global<void*>(NFS_LOCATION_ADDRESS(kHost)), key,
                                    At<const char*>(self, 0x4), 0xff);
                            }
                        }
                    }
                    break;
                }

                entry = NodeOf(At<void*>(entry, 0x4));
                link = At<void*>(row, 0x4);
            }
        }
    }

    // 0x005A570A.
    void* const drag = &At<unsigned char>(self, 0x34);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(drag)->UpdatePointer();

    const int settled = At<int>(self, 0x8c);
    if (settled == 0x2711) {
        if (At<unsigned char>(self, 0xa0) != 0u) {
            const unsigned index = ::nfs::Named<IndexFn>(&::nfs::frontend::IndexOf_586ca0)(
                self, At<void*>(self, 0x24));
            reinterpret_cast<::nfs::frontend::FEScrollBar*>(drag)->Update(
                At<int>(self, 0x18), At<int>(self, 0x1c), At<int>(self, 0x20), static_cast<int>(index));
        }
        return;
    }
    if (settled == 0x2710) {
        ::nfs::CodeAt<EdgeFn>(0x0059b830u)(self);
        return;
    }
    if (settled == -10000) {
        ::nfs::CodeAt<EdgeFn>(0x0059b7f0u)(self);
        return;
    }
    ::nfs::CodeAt<StepFn>(0x0059b470u)(self,
                                           static_cast<unsigned>(settled));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a5540, nfs::frontend::StepListPointer_5a5540);
NFS_DIAGNOSTIC_CODE(0x005a5540, nfs::frontend::StepListPointer_5a5540);
