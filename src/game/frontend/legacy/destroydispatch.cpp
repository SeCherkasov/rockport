#include "game/frontend/garage/customization_channel_availability.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/customization_parts_screen.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int Mode_7a4db0();
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend



// Destroy, Dispatch, Notify, Setup, EA library unit 06.

// 0x007BAD10, 996 bytes. thiscall with two stack arguments -- `ret 0x8` at
// 0x007BAD7F, 0x007BAF1B, 0x007BAF5D, 0x007BAF75, 0x007BAF92, 0x007BB024,
// 0x007BB043, 0x007BB056, 0x007BB092, 0x007BB0BF and 0x007BB0EF. The answer
// is a byte: every exit writes al and none of them writes the rest of eax,
// except the two that end in `neg al; sbb eax,eax; inc eax`.
//
// One code in, one thing done. The code is a four-digit number whose leading
// digit picks a family, and MSVC turned the choice into four jump tables at
// 0x007BB0F4 (0x101..0x105), 0x007BB108 (0x202..0x207), 0x007BB120
// (0x302..0x307) and 0x007BB138 (0x501..0x504) around a ladder of range tests.
// The tables are read out of the image; they stand behind the body and are not
// part of its 996 bytes.
//
// Four things a code can name:
//
//  * A message. The code turns into a number, the mode comes from 0x007A4DB0
//    (cdecl, no arguments: it reads the object at 0x0091CF90), and the pair
//    goes to 0x0058AA90 when the second argument's low byte is set and to
//    0x00576700 when it is not. The answer is the negation of that call's
//    byte: `neg al; sbb eax,eax; inc eax` is 1 when the byte was zero.
//  * A channel. 0x007B60E0 and 0x007B6250 -- both thiscall, `ret 0x8` -- take
//    the code and the second argument straight, and their answer is this
//    body's answer.
//  * A range of codes, walked one at a time through this very body or through
//    one of those two. A walk stops at the first false and answers false;
//    a walk that runs out answers true.
//  * Nothing at all. Every code no range holds answers TRUE, not false, and so
//    does a message whose permission check refuses it -- 0x00677FE0 (cdecl,
//    two stack words) asked about `this + 8`. False is reserved for a walk
//    that was refused partway, which is the only place 0x007BAF58 is reached
//    from.
//
// The check at 0x00677FE0 is made only when the second argument's low byte is
// set; when it is clear the message goes out unasked. The same byte chooses
// between the two senders further down, and it is read as a byte both times --
// `mov bl,BYTE PTR [esp+0xc]` -- while the whole word is what gets handed on
// to the calls that take it, which is how MSVC passes a `bool` parameter
// through.
//
// `mov ecx,edi` at 0x007BB008 is not reproduced: it puts this object in ecx
// ahead of two calls that never read it -- 0x007A4DB0 reads only globals, and
// 0x0058AA90 overwrites ecx with its own first argument before doing anything.
//
// The body calls itself by address, and so does this one: what stands at
// 0x007BAD10 is what must run.

namespace nfs::frontend {
namespace {

// 0x007A4DB0 -- cdecl, no arguments, bare `ret`.
using ModeFn = int();
// 0x0058AA90 -- cdecl, three stack words, bare `ret`.
using SendFn = unsigned char(int mode, int message, int extra);
// 0x00576700 -- cdecl, five stack words, bare `ret`.
using SendWideFn = unsigned char(int mode, int message, int extra, int fourth,
                                 int fifth);
// 0x00677FE0 -- cdecl, two stack words, bare `ret`.
// 0x007B60E0 and 0x007B6250 -- thiscall, two stack words, `ret 0x8`.
// This body itself.
using SelfFn = unsigned char NFS_THISCALL(void* self, int code, int flag);

unsigned char Again(void* self, int code, int flag) {
    return ::nfs::CodeAt<SelfFn>(0x007bad10u)(self, code, flag);
}

// The permission the message families ask about, of the object four words past
// the head of this one.
bool Permitted(void* self, int which) {
    return attrib::JunkmanSlotOperations::HasPart(
               reinterpret_cast<attrib::CollectionHandle*>(
                   static_cast<unsigned char*>(self) + 8), which) != 0;
}

unsigned char Emit(int message, int extra, bool direct) {
    const int mode = ::nfs::Named<ModeFn>(&::nfs::frontend::Mode_7a4db0)();
    unsigned char answered;
    if (direct) {
        answered = ::nfs::CodeAt<SendFn>(0x0058aa90u)(mode, message, extra);
    } else {
        answered =
            ::nfs::CodeAt<SendWideFn>(0x00576700u)(mode, message, extra, 0, 0);
    }
    return static_cast<unsigned char>(answered == 0 ? 1 : 0);
}

}  // namespace

unsigned char NFS_THISCALL Dispatch_7bad10(void* self, int code, int flag) {
    const bool direct = static_cast<unsigned char>(flag) != 0;

    switch (code) {
        // 0x101..0x105: five plain messages, one of them a walk.
        case 0x101:
            return Emit(0x0b, 0, direct);
        case 0x102:
            return Emit(0x0c, 0, direct);
        case 0x103:
            for (int channel = 0x702; channel <= 0x70b; ++channel) {
                if (CustomizationChannelAvailability::CheckAttribute(
                        static_cast<CarCustomizeManager*>(self), channel, flag) == 0) {
                    return 0;
                }
            }
            return 1;
        case 0x104:
            return Emit(0x0e, 0, direct);
        case 0x105:
            return Emit(0x0f, 0, direct);

        // 0x201..0x207: seven messages, each behind its own permission.
        case 0x201:
            if (direct && !Permitted(self, 4)) {
                return 1;
            }
            return Emit(0x08, 0, direct);
        case 0x202:
            if (direct && !Permitted(self, 3)) {
                return 1;
            }
            return Emit(0x07, 0, direct);
        case 0x203:
            if (direct && !Permitted(self, 2)) {
                return 1;
            }
            return Emit(0x06, 0, direct);
        case 0x204:
            if (direct && !Permitted(self, 6)) {
                return 1;
            }
            return Emit(0x0a, 0, direct);
        case 0x205:
            if (direct && !Permitted(self, 0)) {
                return 1;
            }
            return Emit(0x04, 0, direct);
        case 0x206:
            if (direct && !Permitted(self, 1)) {
                return 1;
            }
            return Emit(0x05, 0, direct);
        case 0x207:
            if (direct && !Permitted(self, 5)) {
                return 1;
            }
            return Emit(0x09, 0, direct);

        // 0x301..0x307.
        case 0x301:
            return Emit(0x17, 0, direct);
        case 0x302:
            for (int channel = 0x402; channel <= 0x409; ++channel) {
                if (CustomizationChannelAvailability::CheckKind(
                        static_cast<CarCustomizeManager*>(self), channel, flag) == 0) {
                    return 0;
                }
            }
            return 1;
        case 0x303:
            return Emit(0x18, 0, direct);
        case 0x304:
            return Emit(0x12, 0, direct);
        case 0x305:
            // Three of the 0x5xx codes in a row, and the last one's answer is
            // this one's -- taken as a truth value, not passed through.
            if (Again(self, 0x501, flag) == 0) {
                return 0;
            }
            if (Again(self, 0x505, flag) == 0) {
                return 0;
            }
            return static_cast<unsigned char>(Again(self, 0x503, flag) != 0 ? 1
                                                                            : 0);
        case 0x306:
            return Emit(0x2b, 0, direct);
        case 0x307:
            return Emit(0x11, 0, direct);

        // 0x501..0x506 and 0x601..0x606: a message with a second number
        // beside it. Everything else in this family leaves that number zero.
        case 0x501:
        case 0x502:
            return Emit(0x2c, 1, direct);
        case 0x503:
        case 0x504:
        case 0x601:
        case 0x602:
        case 0x603:
        case 0x604:
        case 0x605:
        case 0x606:
            return Emit(0x2e, 2, direct);
        case 0x505:
        case 0x506:
            return Emit(0x30, 3, direct);

        // 0x801..0x803: the three families above, walked whole.
        case 0x801:
            for (int inner = 0x101; inner <= 0x105; ++inner) {
                if (Again(self, inner, flag) == 0) {
                    return 0;
                }
            }
            return 1;
        case 0x802:
            for (int inner = 0x201; inner <= 0x207; ++inner) {
                if (Again(self, inner, flag) == 0) {
                    return 0;
                }
            }
            return 1;
        case 0x803:
            for (int inner = 0x301; inner <= 0x307; ++inner) {
                if (Again(self, inner, flag) == 0) {
                    return 0;
                }
            }
            return 1;

        default:
            break;
    }

    // 0x402..0x409 and 0x702..0x70B are ranges rather than cases: the code
    // itself is handed to the channel and its answer is the answer.
    if (code >= 0x402 && code <= 0x409) {
        return CustomizationChannelAvailability::CheckKind(
            static_cast<CarCustomizeManager*>(self), code, flag);
    }
    if (code >= 0x702 && code <= 0x70b) {
        return CustomizationChannelAvailability::CheckAttribute(
            static_cast<CarCustomizeManager*>(self), code, flag);
    }
    return 1;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007BCFF0, 98 bytes. Destructor: stores the vtable 0x008B7EA4, unloads
// the custom HUD packs (0x007A6C60, cdecl, no arguments) when the byte at
// 0x009B9EB0 and the byte +0x1C8 are both set, then runs the base
// destructor 0x007BCF80, whose eax the original leaves in place. The
// exception frame is not reproduced. thiscall, ret.
using Unload7bcff0Fn = void();
using BaseDtor7bcff0Fn = void* NFS_THISCALL(void* self);


}  // namespace nfs::frontend

NFS_BIND_CODE(0x007bad10, nfs::frontend::Dispatch_7bad10);
NFS_DIAGNOSTIC_CODE(0x007bad10, nfs::frontend::Dispatch_7bad10);
