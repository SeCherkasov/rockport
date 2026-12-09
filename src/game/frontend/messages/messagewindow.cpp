#include "game/frontend/widgets/fe_scroll_bar.h"
#include "core/hook.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"
#include "game/frontend/online/lobby_chat_dialog.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void WidenBounded_519fc0(unsigned short* out, const char* text, unsigned room);
}  // namespace nfs::frontend



// 0x00524390, 242 bytes, thiscall and nothing on the stack: `mov esi,ecx` at
// 0x00524391 and a bare `ret` at 0x00524481. Two callers, 0x00524490 and
// 0x00557E20.
//
// The object carries a narrow message at +0x154 and a record at +0x1154. The
// null guard on that record is the first thing the body does (0x0052439B) and
// it leaves through the same `pop esi` as the rest, so nothing else runs.
//
// Two scans cut a window out of the message, both over '\n' (dl is loaded with
// 0x0A once, at 0x005243C0, and both loops use it).
//
// The first walks backwards from the end of the string, counting newlines at
// cursor[-1], and stops the moment the count passes the word at +0x1164 --
// `jg` at 0x005243D2 leaves the cursor where it stands, one past that
// newline, rather than stepping over it. The limit is re-read from the object
// on every newline, as the original re-reads it.
//
// The second walks forward from there to the end of the string, counting
// newlines again, and stops once twelve have gone by (`jge 0xc` at
// 0x005243EC). Note that it counts the newline it is standing on and then
// leaves the cursor past it, so the run it measures ends after the twelfth
// line's terminator.
//
// The run is widened into the record's wide buffer at +0x64. The reservation
// asks for run + 1 units and the widening is given run: `push ecx; inc ecx;
// push eax; push ecx` at 0x005243F4 pushes the raw length first and the
// incremented one last, and 0x005B9210 takes the last of them (`ret 0x4`)
// while the three words left over are 0x00519FC0's, cleared by the `add
// esp,0xc` at 0x0052441F.
//
// Then the record's flag word at +0x1C takes 0x400802, and the scroll bar at
// +0xF8 is brought up to date. Twelve lines is the page: at or below that the
// arrows are turned off with a zero and nothing else happens, above it they
// are turned on and both of them are lit (0x005899F0 with 1 and with 2, each
// with a 1). The thumb is placed last, with the page as the position, the
// total as the span and the distance from the window's first line to the total
// as the number of stops -- clamped up to one by the `jge` at 0x00524469 --
// and -1 for the row, which is what says "no row named".

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr char kNewline = '\n';
constexpr int kPageLines = 0xc;

// 0x00460C50: bStrLen. cdecl, bare `ret`. Replaced by nfs::str::Length, hence
// CodeAt.
using LengthFn = unsigned(const char* text);


// 0x00519FC0: a narrow string widened into that buffer, the terminator counted
// out of the limit. cdecl, bare `ret`, three words. Replaced by
// nfs::frontend::WidenBounded_519fc0, hence CodeAt.
using WidenFn = void(unsigned short* out, const char* text, unsigned room);

// 0x00589A70: the pair of arrows shown or hidden. thiscall, `ret 0x4` over one
// byte. Its only caller is this body, and it is still the game's own.
using ShowArrowsFn = void NFS_THISCALL(void* self, char shown);



}  // namespace

void NFS_THISCALL PublishMessageWindow_524390(void* self) {
    auto* const obj = static_cast<LobbyChatDialog*>(self);
    void* const record = obj->field_1154;
    if (record == nullptr) {
        return;
    }

    char* const text = static_cast<char*>(self) + 0x154;
    char* const end = text + ::nfs::CodeAt<LengthFn>(0x00460c50u)(text);

    char* cursor = end;
    if (end > text) {
        int seen = 0;
        for (;;) {
            if (cursor[-1] == kNewline) {
                ++seen;
                if (seen > At<int>(self, 0x1164)) {
                    break;
                }
            }
            --cursor;
            if (cursor <= text) {
                break;
            }
        }
    }

    char* scan = cursor;
    if (scan < end) {
        int seen = 0;
        for (;;) {
            const char letter = *scan;
            ++scan;
            if (letter == kNewline) {
                ++seen;
                if (seen >= kPageLines) {
                    break;
                }
            }
            if (scan >= end) {
                break;
            }
        }
    }

    const unsigned run = static_cast<unsigned>(scan - cursor);
    void* const buffer = reinterpret_cast<FEWideString*>(
        static_cast<unsigned char*>(record) + 0x64)->ReserveBuffer(run + 1u);
    ::nfs::Named<WidenFn>(&::nfs::frontend::WidenBounded_519fc0)(static_cast<unsigned short*>(buffer),
                                        cursor, run);

    At<unsigned>(obj->field_1154, 0x1c) |= 0x400802u;

    void* const bar = static_cast<unsigned char*>(self) + 0xf8;
    const int total = At<int>(self, 0x1168);
    if (total <= kPageLines) {
        ::nfs::CodeAt<ShowArrowsFn>(0x00589a70u)(bar, 0);
    } else {
        ::nfs::CodeAt<ShowArrowsFn>(0x00589a70u)(bar, 1);
        reinterpret_cast<::nfs::frontend::FEScrollBar*>(bar)->SetArrowHighlighted(1, 1);
        reinterpret_cast<::nfs::frontend::FEScrollBar*>(bar)->SetArrowHighlighted(2, 1);
    }

    const int span = At<int>(self, 0x1168);
    int steps = span - At<int>(self, 0x1164) + 1;
    if (steps < 1) {
        steps = 1;
    }
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(bar)->Update(kPageLines, span, steps, -1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524390, nfs::frontend::PublishMessageWindow_524390);
NFS_DIAGNOSTIC_CODE(0x00524390, nfs::frontend::PublishMessageWindow_524390);
