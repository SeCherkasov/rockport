#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/ui_date_menu.h"
#include "core/original_data/shared/objects.h"

// Two bodies that have nothing in common but their shape: each is a switch on
// one value and nothing else. 0x0058A680 answers whether a control is held;
// 0x00593BA0 is one screen's message handler. They share a file because both
// are pure dispatch, and because both are written the same way -- one `switch`
// and no cleverness, with the original's ordering kept where the original's
// ordering is the answer.
//
// -- calls written as CodeAt ----------------------------------------------
//
// Every call either body makes is spelled `CodeAt` on the address the original
// names, including 0x0058A680's call to itself. `OriginalAt` would be wrong on
// an address we have replaced -- it means "the game's own code" and would
// reach the game's bytes, which our own `E9` no longer lets run -- and a call
// by our own name would be wrong on an address the module has yielded to a
// neighbouring plugin. `CodeAt` says "the code that lives here", which is what
// the original itself said.
//
// The `ret` operand of each target is written beside it. That operand is what
// fixes the convention, and `make abi` re-checks every one.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// 0x0058A680 as it names itself.                                       // ret
using QueryHeldFn = unsigned char(void* owner, int code, void* filter);
constexpr unsigned kQueryHeld = 0x0058a680u;

// The four the message handler reaches. The first is free, the rest are
// members and take their object in ecx.
using PostToFn = int(void* target, unsigned key, int flag);              // ret
using PumpFn = int NFS_THISCALL(void* self, int flag);               // ret 0x4
using StepPageFn = int NFS_THISCALL(void* self, int direction);      // ret 0x4
using RefreshFn = int NFS_THISCALL(void* self);                         // ret

constexpr unsigned kPostTo = 0x00514d10u;
constexpr unsigned kStepPage = 0x00574020u;
constexpr unsigned kRefresh = 0x00588f60u;

}  // namespace

// 0x0058A680: `bool IsControlHeld(void* owner, int code, void* filter)`
//
// cdecl, plain `ret`, and the answer is the byte in al -- `xor al,al` or
// `mov al,0x1`, then `or al,bl`. The caller that exists is the body itself, so
// the answer is a byte here too.
//
// The code is one to fifty six. The original turns it into a handler through
// two tables laid down right after the body: a byte per code at 0x0058A898
// picking one of twenty entries at 0x0058A848. Nineteen of those entries set a
// binding number and fall through to the scan; three of them are groups, which
// ask the body itself about each member and answer with the disjunction; the
// twentieth answers false at once. That mapping is written out below as the
// switch it stands for, because a switch is what it means and because the two
// tables are data of the original, not of ours.
//
// Two things about the mapping are worth naming, because both look like slips
// and are not. The group under code 1 asks about eleven, twelve, thirteen,
// fourteen, fifteen, seventeen and twenty five -- sixteen is *not* among them,
// and the byte table is what says so. And codes sixteen, eighteen, twenty four
// and forty three map onto the entry that answers false without looking at
// anything.
//
// The groups leave the binding number at nought and still fall into the scan,
// so a record whose binding is nought and whose state is one makes a group
// answer true on its own. That is the original's control flow -- `jmp
// 0x58a800` out of each group -- and not an omission here.
//
// The scan walks sixty three records of twelve bytes from 0x0091D928. A record
// matches when its binding is the wanted one, when its second word is nought
// or the wanted binding is fourteen, and when its third word is one. The
// pointer carries an empty asm barrier so that GCC cannot fold the base and an
// offset into one literal: `make consts` reads the literals, and a folded one
// is a game address that the original never names.
unsigned char IsControlHeld_58a680(void* owner, int code, void* filter) {
    if (static_cast<unsigned>(code - 1) > 0x37u) {
        return 0;
    }

    unsigned char group = 0;
    int wanted = 0;

    switch (code) {
        case 1: {
            QueryHeldFn* const ask = ::nfs::CodeAt<QueryHeldFn>(kQueryHeld);
            group = ask(owner, 0x0b, filter);
            group |= ask(owner, 0x0c, filter);
            group |= ask(owner, 0x0d, filter);
            group |= ask(owner, 0x0e, filter);
            group |= ask(owner, 0x0f, filter);
            group |= ask(owner, 0x11, filter);
            group |= ask(owner, 0x19, filter);
            break;
        }
        case 2: {
            QueryHeldFn* const ask = ::nfs::CodeAt<QueryHeldFn>(kQueryHeld);
            group = ask(owner, 0x04, filter);
            group |= ask(owner, 0x05, filter);
            group |= ask(owner, 0x06, filter);
            group |= ask(owner, 0x07, filter);
            group |= ask(owner, 0x08, filter);
            group |= ask(owner, 0x09, filter);
            group |= ask(owner, 0x0a, filter);
            break;
        }
        case 3: {
            QueryHeldFn* const ask = ::nfs::CodeAt<QueryHeldFn>(kQueryHeld);
            group = ask(owner, 0x13, filter);
            group |= ask(owner, 0x23, filter);
            group |= ask(owner, 0x2c, filter);
            break;
        }

        case 4: wanted = 0x06; break;
        case 5: wanted = 0x01; break;
        case 6: wanted = 0x05; break;
        case 7: wanted = 0x07; break;
        case 8: wanted = 0x02; break;
        case 9: wanted = 0x04; break;
        case 10: wanted = 0x03; break;
        case 11: wanted = 0x08; break;
        case 12: wanted = 0x0a; break;
        case 13: wanted = 0x0b; break;
        case 14: wanted = 0x09; break;
        case 15: wanted = 0x0c; break;
        case 17: wanted = 0x0d; break;

        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
            wanted = 0x10;
            break;

        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
            wanted = 0x0b;
            break;

        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
        case 41:
        case 42:
            wanted = 0x0e;
            break;

        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
        case 56:
            wanted = 0x0f;
            break;

        // 16, 18, 24 and 43 reach the entry that answers false at once, and
        // it answers without the disjunction because there is nothing in it.
        default:
            return 0;
    }

    unsigned char held = 0;
    for (const volatile auto& row : ::nfs::frontend::CareerMarkerRecords().primary) {
        if (static_cast<int>(row.key_0) == wanted && (row.key_1 == 0 || wanted == 0x0e) &&
            row.active == 1) {
            held = 1;
            break;
        }
    }

    return static_cast<unsigned char>(held | group);
}

// 0x00593BA0: one screen's message handler.
//
// thiscall, `ret 0x10`. Four stack arguments, of which the body reads only the
// first -- the message key. The other three are named here so the operand of
// the `ret` comes out right; nothing can be said about them from this body.
//
// The answer is whatever the last call left in eax, and on the path where no
// case matches it is the key itself, which is still in eax from the compare
// chain. No call site for this handler exists in the image -- it is reached
// through a table -- so the honest thing is to hand the same value back rather
// than declare the body void and leave eax to the code generator. The eighty
// two message posters already in this tree are written the same way.
//
// The object's fields the body touches:
//
//   +0x2C  three page objects, indexed by +0x48
//   +0x44  the record being edited, or nought
//   +0x4C  three words copied into the record at its +0x4C, +0x50, +0x54;
//          the last is read as a half word and stored as a whole one
//   +0x48  which of the three pages is current: nought, one or two, and the
//          two shifting cases wrap it by hand
//
// The two shifting cases are mirror images and both are written out: the key
// 0x9120409E steps back, wrapping below nought onto two, and 0xB5971BF1 steps
// forward, wrapping above two onto nought. Each posts 0x7AB5521A to the page
// it leaves and 0x249DB7B7 to the page it arrives at, and each re-reads +0x48
// between the two, which is what makes the wrap take effect.
int NFS_THISCALL HandleScreenMessage_593ba0(void* self, unsigned key,
                                            unsigned first, unsigned second,
                                            unsigned third) {
    auto* const object = static_cast<::nfs::frontend::UIDateMenu*>(self);
    static_cast<void>(first);
    static_cast<void>(second);
    static_cast<void>(third);

    switch (key) {
        case 0x35f8620bu: {
            void* const page =
                At<void*>(self, 0x2c + At<unsigned>(self, 0x48) * 4);
            return ::nfs::CodeAt<PostToFn>(kPostTo)(page, 0x249db7b7u, 1);
        }

        case 0x0c407210u:
        case 0x406415e3u: {
            void* const record = object->field_44;
            if (record != nullptr && At<void*>(record, 0x58) != nullptr) {
                const unsigned short high = At<unsigned short>(self, 0x54);
                const unsigned middle = At<unsigned>(self, 0x50);
                const unsigned low = At<unsigned>(self, 0x4c);
                At<unsigned>(record, 0x4c) = low;
                At<unsigned>(record, 0x50) = middle;
                At<unsigned>(record, 0x54) = high;

                void* const owner = At<void*>(object->field_44, 0x58);
                PostScreenEvent(
                    NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xda52af6bu),
                    static_cast<const char*>(owner), 0xff);
            }
            return ::nfs::frontend::ScreenPackageStack::PopAs<PumpFn>(NFS_OBJ(publishedFrontendController), 1);
        }

        case 0x72619778u:
            return ::nfs::CodeAt<StepPageFn>(kStepPage)(self, 1);

        case 0x911ab364u: {
            void* const record = object->field_44;
            void* const owner =
                record != nullptr ? At<void*>(record, 0x58) : nullptr;
            if (owner != nullptr) {
                PostScreenEvent(
                    NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xaadd0187u),
                    static_cast<const char*>(owner), 0xff);
            }
            return ::nfs::frontend::ScreenPackageStack::PopAs<PumpFn>(NFS_OBJ(publishedFrontendController), 1);
        }

        case 0x911c0a4bu:
            return ::nfs::CodeAt<StepPageFn>(kStepPage)(self, -1);

        case 0x9120409eu: {
            void* const leaving =
                At<void*>(self, 0x2c + At<unsigned>(self, 0x48) * 4);
            ::nfs::CodeAt<PostToFn>(kPostTo)(leaving, 0x7ab5521au, 1);

            const int stepped = At<int>(self, 0x48) - 1;
            At<int>(self, 0x48) = stepped;
            if (stepped < 0) {
                At<int>(self, 0x48) = 2;
            }

            void* const arriving =
                At<void*>(self, 0x2c + At<unsigned>(self, 0x48) * 4);
            return ::nfs::CodeAt<PostToFn>(kPostTo)(arriving, 0x249db7b7u, 1);
        }

        case 0x9803f6e2u:
            return ::nfs::CodeAt<RefreshFn>(kRefresh)(self);

        case 0xb5971bf1u: {
            void* const leaving =
                At<void*>(self, 0x2c + At<unsigned>(self, 0x48) * 4);
            ::nfs::CodeAt<PostToFn>(kPostTo)(leaving, 0x7ab5521au, 1);

            const int stepped = At<int>(self, 0x48) + 1;
            At<int>(self, 0x48) = stepped;
            if (stepped > 2) {
                At<int>(self, 0x48) = 0;
            }

            void* const arriving =
                At<void*>(self, 0x2c + At<unsigned>(self, 0x48) * 4);
            return ::nfs::CodeAt<PostToFn>(kPostTo)(arriving, 0x249db7b7u, 1);
        }

        default:
            break;
    }

    return static_cast<int>(key);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058a680, nfs::frontend::IsControlHeld_58a680);
NFS_DIAGNOSTIC_CODE(0x0058a680, nfs::frontend::IsControlHeld_58a680);
NFS_BIND_CODE(0x00593ba0, nfs::frontend::HandleScreenMessage_593ba0);
NFS_DIAGNOSTIC_CODE(0x00593ba0, nfs::frontend::HandleScreenMessage_593ba0);
