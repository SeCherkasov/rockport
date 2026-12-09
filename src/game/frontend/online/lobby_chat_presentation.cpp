#include "game/frontend/online/lobby_chat_dialog.h"
#include "core/hook.h"

namespace nfs::sweep22 {
long double NFS_THISCALL MeasureRun_586130(void*, const unsigned short*,
    unsigned, unsigned, unsigned char);
}  // namespace nfs::sweep22

namespace nfs::frontend {
void NFS_THISCALL PublishMessageWindow_524390(void*);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00586130: how wide the run is. thiscall, four stack words, `ret 0x10`.
// Replaced by nfs::sweep22::MeasureRun_586130, and the original reaches it by
// a plain `call`, hence CodeAt.
using MeasureFn = long double NFS_THISCALL(void* font,
                                           const unsigned short* text,
                                           unsigned style, unsigned limit,
                                           unsigned char cut);

constexpr unsigned kWide = 152u;

// The frame buffer the original builds, terminator included. `cap` of nought
// means "no cap", which is how the first pass is written.
void Widen(unsigned short* out, const char* text, int cap) {
    if (text != nullptr && *text != 0) {
        const char* from = text;
        int copied = 0;
        for (;;) {
            if (cap != 0 && copied == cap) {
                break;
            }
            *out++ = static_cast<unsigned short>(static_cast<short>(*from));
            ++from;
            ++copied;
            if (*from == 0) {
                break;
            }
        }
    }
    *out = 0;
}

}  // namespace

// 0x00524230: keep the wide scratch and both ST0 comparisons in this frame.
int NFS_THISCALL LobbyChatDialog::FitMessageCharacters(
    LobbyChatDialog* self, const char* text) {
    auto* const obj = static_cast<LobbyChatDialog*>(self);
    // The original measures the string with a plain byte loop at 0x00524250
    // and calls nothing. The barrier is what keeps -O3 from turning this into
    // a call to strlen: the original makes no call there.
    int length = 0;
    while (text[length] != 0) {
        ++length;
        __asm__ volatile("" ::: "memory");
    }

    unsigned short wide[kWide];
    Widen(wide, text, 0);

    void* const font = obj->field_1158;
    const unsigned style = obj->field_1160;
    const long double bound =
        static_cast<long double>(At<int>(self, 0x115c) - 0x10);

    int taken = length;
    if (!(bound <= ::nfs::Named<MeasureFn>(&::nfs::sweep22::MeasureRun_586130)(font, wide, style, 0u,
                                                         0u))) {
        return taken;
    }

    for (;;) {
        --taken;
        if (taken <= 1) {
            break;
        }
        Widen(wide, text, taken - 1);
        if (!(bound <= ::nfs::Named<MeasureFn>(&::nfs::sweep22::MeasureRun_586130)(font, wide, style,
                                                             0u, 0u))) {
            break;
        }
    }

    if (taken >= length) {
        return taken;
    }

    // Back up to the last space, then over the run of spaces before it.
    int at = taken - 1;
    if (at <= 0) {
        return taken;
    }
    while (text[at] != ' ') {
        --at;
        if (at <= 0) {
            return taken;
        }
    }

    const int lastSpace = at;
    while (text[at] == ' ') {
        --at;
        if (at <= 0) {
            return lastSpace + 1;
        }
    }
    return at + 1;
}

// 0x00524490: rewrite and wrap the borrowed mutable line before publication.
void NFS_THISCALL LobbyChatDialog::AppendWrappedMessage(
    LobbyChatDialog* self, char* text) {
    if (*text != 0) {
        char* scan = text;
        do {
            if (*scan == '^') {
                *scan = '*';
            }
            ++scan;
        } while (*scan != 0);
    }
    char* rest = text;
    while (*rest != 0) {
        const int taken =
            LobbyChatDialog::FitMessageCharacters(self, rest);
        if (taken + 1 >= 0x1000) {
            return;
        }
        LobbyChatDialog::AppendMessageLine(self, rest, taken);
        char last = rest[taken];
        rest += taken;
        if (last == ' ') {
            do {
                last = rest[1];
                ++rest;
            } while (last == ' ');
        }
    }
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::PublishMessageWindow_524390)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524230, nfs::frontend::LobbyChatDialog::FitMessageCharacters);
NFS_DIAGNOSTIC_CODE(0x00524230, nfs::frontend::LobbyChatDialog::FitMessageCharacters);
NFS_BIND_CODE(0x00524490, nfs::frontend::LobbyChatDialog::AppendWrappedMessage);
NFS_DIAGNOSTIC_CODE(0x00524490, nfs::frontend::LobbyChatDialog::AppendWrappedMessage);
