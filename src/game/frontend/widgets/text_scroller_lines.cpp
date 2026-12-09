#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/festring.h"
#include "game/string/formatting/formatter.h"
#include "game/frontend/widgets/text_scroller.h"

#include "core/original.h"
#include "game/string/string.h"

namespace nfs::sweep22 {
long double NFS_THISCALL CharWidth_586050(void* font, unsigned code,
                                         int previous, unsigned flags);
}
namespace nfs::frontend {
void* NFS_STDCALL ResolveMarkerLine_572210(const unsigned short* text);

namespace {
int Signed(unsigned value) {
    return __builtin_bit_cast(int, value);
}

int Add(int first, int second) {
    return Signed(static_cast<unsigned>(first) + static_cast<unsigned>(second));
}

const unsigned short* Advance(const unsigned short* text, unsigned count) {
    return reinterpret_cast<const unsigned short*>(
        reinterpret_cast<unsigned>(text) + count * 2u);
}

int Distance(const unsigned short* last, const unsigned short* first) {
    return Signed(reinterpret_cast<unsigned>(last) -
                  reinterpret_cast<unsigned>(first)) >> 1;
}

unsigned short Read(const unsigned short* text) {
    return *static_cast<const volatile unsigned short*>(text);
}

long double Accumulate(volatile float& rounded, long double width) {
    long double sum;
    // The next character adds the FST32 value; this character's comparison
    // uses the wide sum left in ST0.
    asm volatile("fadds %1\n\tfsts %1"
                 : "=t"(sum), "+m"(rounded)
                 : "0"(width)
                 : "memory");
    return sum;
}
}  // namespace

void TextScroller::FillLines(int first) {
    FillLinesBorrowed(&first);
}

void TextScroller::FillLinesBorrowed(const volatile int* firstCell) {
    volatile TextScroller* const fields = this;
    if (fields->owner == nullptr) {
        return;
    }
    if (fields->visibleRows <= 0) {
        return;
    }
    // The line-table cursor is held; the comparison reloads the original
    // first-row cell after each Print callback (5759A0).
    unsigned lineOffset = static_cast<unsigned>(*firstCell) * 4u;
    for (int row = 0;; row = Add(row, 1), lineOffset += 4u) {
        unsigned empty = 0;
        char name[0x24];
        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, namePattern, Add(row, 1));
        const int first = *firstCell;
        const int total = fields->lineCount;
        const bool populated = Add(row, first) < total;
        void* const screen = fields->owner;
        void* const package = *reinterpret_cast<void* const volatile*>(
            static_cast<unsigned char*>(screen) + 0x10);
        const unsigned key = ::nfs::str::HashUpperUnsigned(name);
        void* const string = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package), key, FEObjectKind::Text);
        void* text;
        if (populated) {
            unsigned short** const table = fields->lines;
            using Word __attribute__((may_alias)) = unsigned;
            const unsigned address = reinterpret_cast<unsigned>(table) +
                lineOffset;
            text = reinterpret_cast<void*>(
                *reinterpret_cast<const volatile Word*>(address));
        } else {
            text = &empty;
        }
        ::nfs::frontend::FEString::PublishWide(string, text);
        auto* const flags = reinterpret_cast<volatile unsigned*>(
            static_cast<unsigned char*>(string) + 0x1c);
        *flags |= 0x02000000u;
        const int shown = fields->visibleRows;
        if (Add(row, 1) >= shown) {
            break;
        }
    }
}

int TextScroller::WrapLines(const unsigned short* start,
                            const unsigned short* end, char measureOnly,
                            int* consumed) {
    return WrapLinesBorrowed(&start, &end, &measureOnly, &consumed);
}

int TextScroller::WrapLinesBorrowed(
    const unsigned short* volatile* startCell,
    const unsigned short* const volatile* endCell,
    const volatile char* measureCell, int* const volatile* consumedCell) {
    volatile TextScroller* const fields = this;
    int linesMade = 0;
    int* consumed = *consumedCell;
    if (consumed != nullptr) {
        *consumed = 0;
    }
    const unsigned short* end = *endCell;
    const unsigned short* lineStart = *startCell;
    if (reinterpret_cast<unsigned>(end) <= reinterpret_cast<unsigned>(lineStart)) {
        return 0;
    }

    for (;;) {
        const int available = Signed(static_cast<unsigned>(fields->width) - 16u);
        const int remaining = Distance(end, lineStart);
        int taken = 0;
        int kern = 0;
        volatile float accumulated = 0.0f;
        const unsigned short* cursor = lineStart;

        if (static_cast<long double>(available) > 0.0L) {
            for (;;) {
                if (reinterpret_cast<unsigned>(cursor) >=
                    reinterpret_cast<unsigned>(*endCell)) {
                    break;
                }
                const unsigned short ch = Read(cursor);
                if (ch == 0x000au || ch == 0x005eu) {
                    lineStart = *startCell;
                    break;
                }

                long double width = 0.0L;
                bool marker = false;
                if (ch == 0x0024u) {
                    unsigned length = 0;
                    const unsigned short* scan = Advance(cursor, 1);
                    unsigned short probe = Read(scan);
                    while (probe != 0u && probe != 0x0024u) {
                        probe = Read(Advance(scan, 1));
                        scan = Advance(scan, 1);
                        ++length;
                    }
                    if (length != 0u) {
                        marker = true;
                        void* const markerFont = fields->font;
                        static_cast<void>(markerFont);
                        void* const line = ResolveMarkerLine_572210(cursor);
                        if (line != nullptr) {
                            const short markerWidth =
                                *reinterpret_cast<const volatile short*>(
                                    static_cast<unsigned char*>(line) + 0x44);
                            width = static_cast<long double>(markerWidth);
                        }
                    }
                }

                if (!marker) {
                    width = ::nfs::sweep22::CharWidth_586050(
                        fields->font, ch, kern, 0u);
                }
                const bool startsMarker = marker && Read(cursor) == 0x0024u;
                const long double sum = Accumulate(accumulated, width);
                if (marker) {
                    const unsigned short* after = cursor;
                    // ResolveMarker may have changed the text. The original
                    // rechecks the opening '$' before skipping the marker.
                    if (startsMarker) {
                        after = Advance(cursor, 1);
                        unsigned short tail = Read(after);
                        if (tail != 0x0024u) {
                            while (tail != 0u && tail != 0x0024u) {
                                tail = Read(Advance(after, 1));
                                after = Advance(after, 1);
                            }
                            after = Advance(after, 1);
                        }
                    }
                    taken = Add(taken, Distance(after, cursor));
                    cursor = after;
                    kern = 0;
                } else {
                    taken = Add(taken, 1);
                    cursor = Advance(cursor, 1);
                    kern = Read(cursor);
                }

                const int bound =
                    Signed(static_cast<unsigned>(fields->width) - 16u);
                // Native reloads S4 after callbacks while the scan cursor
                // and this line's remaining-count snapshot stay held.
                lineStart = *startCell;
                if (!(sum < static_cast<long double>(bound))) {
                    break;
                }
            }
        }

        if (taken >= remaining) {
            if (*measureCell == 0) {
                AppendLine(lineStart, static_cast<unsigned>(taken));
            }
            consumed = *consumedCell;
            if (consumed != nullptr) {
                *consumed = Add(*consumed, Add(taken, 1));
            }
            return Add(linesMade, 1);
        }

        int at = Add(taken, -1);
        while (at > 0) {
            if (Read(Advance(lineStart, static_cast<unsigned>(at))) == 0x0020u) {
                taken = Add(at, 1);
                break;
            }
            at = Add(at, -1);
        }
        if (*measureCell == 0) {
            AppendLine(lineStart, static_cast<unsigned>(taken));
        }
        consumed = *consumedCell;
        if (consumed != nullptr) {
            *consumed = Add(*consumed, Add(taken, 1));
        }
        linesMade = Add(linesMade, 1);
        end = *endCell;
        const unsigned short* const next =
            Advance(lineStart, static_cast<unsigned>(taken));
        // 589CF3 replaces the original S4 home for the next outer line.
        *startCell = next;
        if (reinterpret_cast<unsigned>(end) <= reinterpret_cast<unsigned>(next)) {
            return linesMade;
        }
        lineStart = next;
    }
}

int TextScroller::MeasureLines(const unsigned short* start,
                               const unsigned short* end, int* consumed) {
    return WrapLines(start, end, 1, consumed);
}

int TextScroller::MeasureLinesInto(const unsigned short* start,
                                  const unsigned short* end,
                                  int* result, int* consumed) {
    return MeasureLinesIntoBorrowed(start, end, &result, consumed);
}

int TextScroller::MeasureLinesIntoBorrowed(
    const unsigned short* start, const unsigned short* end,
    int* const volatile* resultCell, int* consumed) {
    const int count = MeasureLines(start, end, consumed);
    // 593EC6 reloads S12 after wrapping, which may overwrite that same cell.
    int* const destination = *resultCell;
    *destination = count;
    return count;
}

}  // namespace nfs::frontend
