#include "game/time/published_clock_ticks.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/fedialogscreen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
inline unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
inline long double Wide(int value) { return value; }
inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }
using PostKeyFn = void(void*, unsigned);
using SelfPostFn = void NFS_THISCALL(void*, unsigned, int, int, int);
}  // namespace

// Native57EE60: ECX screen, four words, void RET16. The last word is unread.
void NFS_THISCALL feDialogScreen::HandleNotification(
    feDialogScreen* self, unsigned message, void* second, unsigned third, unsigned) {
    if (message == 0x35f8620bu) {
        self->RestoreChoice();
        return;
    }
    if (message == 0x1b91ebf4u) {
        self->field_274 = third;
        return;
    }
    if (message == 0x0c407210u) {
        self->CommitChoice(second);
        return;
    }
    if (message == 0x72619778u || message == 0x911c0a4bu) {
        self->NavigateChoice(message, second);
        return;
    }
    if (message == 0x911ab364u) {
        if (*Byte(self, 0x264) == 0) {
            return;
        }
        self->field_2c = self->field_250;
        ::nfs::frontend::OwnedDialogSession::Dismiss(self->field_26c);
        return;
    }
    if (message != 0xc98356bau) {
        return;
    }
    self->UpdateTimedCaption();
}

void feDialogScreen::RestoreChoice() {
    if (At<int>(this, 0x260) == 0) {
        return;
    }
    const int stage = field_254;
    if (stage == 0) {
        ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                          0xb8a7c6ccu);
    } else if (stage == 1) {
        ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                          0xb8a7c6cdu);
    } else if (stage == 2) {
        ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                          0xb8a7c6ceu);
    }
    field_30 = field_254;
}

void feDialogScreen::CommitChoice(void* second) {
    const unsigned key = At<unsigned>(second, 0x10);
    if (key == 0xb8a7c6ccu) {
        if (At<int>(this, 0x260) == 0) {
            return;
        }
        field_2c = field_23c;
    } else if (key == 0xb8a7c6cdu) {
        if (At<int>(this, 0x260) == 0) {
            return;
        }
        field_2c = field_244;
    } else if (key == 0xb8a7c6ceu) {
        if (At<int>(this, 0x260) == 0) {
            return;
        }
        field_2c = field_24c;
    } else {
        return;
    }
    ::nfs::frontend::OwnedDialogSession::Dismiss(field_26c);
}

void feDialogScreen::NavigateChoice(unsigned message, void* second) {
    if (message == 0x72619778u) {
        const unsigned key = At<unsigned>(second, 0x10);
        // 0x0057EF8E: when the key is this one but the count is not three,
        // the fall-through lands on the next compare, which this key fails.
        if (key == 0xb8a7c6cdu && At<int>(this, 0x260) == 3) {
            ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                              0xb8a7c6ccu);
            return;
        }
        if (key != 0xb8a7c6ceu) {
            return;
        }
        if (At<int>(this, 0x260) == 1) {
            return;
        }
        ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                          0xb8a7c6cdu);
        return;
    }
    if (message == 0x911c0a4bu) {
        const unsigned key = At<unsigned>(second, 0x10);
        // 0x0057F085 jumps past the count check of the arm above, straight to
        // the post itself.
        if (key == 0xb8a7c6ccu) {
            ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                              0xb8a7c6cdu);
            return;
        }
        if (key != 0xb8a7c6cdu) {
            return;
        }
        ::nfs::CodeAt<PostKeyFn>(0x00515e90u)(field_10,
                                          0xb8a7c6ceu);
        return;
    }
}

void feDialogScreen::UpdateTimedCaption() {
    if (At<int>(this, 0x234) != 5) {
        return;
    }
    // 0x007C4B80 is the CRT's _ftol; the original reaches it by a call and we
    // write the truncation it performs.
    const int elapsed = static_cast<int>(
        Wide(Global<int>(NFS_AT(publishedWallClockTicks)) - field_278) *
        Global<const float>(NFS_AT(sharedQuarterMillisecond)));
    const int whole = static_cast<int>(field_270);
    ::nfs::frontend::FormatPackageText(
        field_10, 0x1e2640fau,
        reinterpret_cast<const char*>(Byte(this, 0x34)), whole - elapsed);
    // 0x0057F05E: the mask takes C0 alone, so the `jne` that leaves carries
    // `less` and `unordered` away together and what stays is a plain `>=`.
    if (!(Wide(elapsed) >= field_270)) {
        return;
    }
    reinterpret_cast<SelfPostFn*>(VtableOf(this)[1])(this, 0x911ab364u, 0, 0,
                                                  0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057ee60, nfs::frontend::feDialogScreen::HandleNotification);
NFS_DIAGNOSTIC_CODE(0x0057ee60, nfs::frontend::feDialogScreen::HandleNotification);
