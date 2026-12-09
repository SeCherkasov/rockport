#include "platform/win32/strmtrap.h"

#include <windows.h>

#include "core/config.h"
#include "core/log.h"
#include "platform/win32/crash.h"

namespace nfs {
namespace {

bool g_on = false;
unsigned g_armed = 0;

// One stream buffer as 0x004B2BA0 laid it out. `low` is zero for a free
// slot. The shadow holds, per channel, the last cursor a legitimate writer
// stored, and `known` which of them have been stored at all: the channel
// table leaves +0x0C as the heap handed it over, in the original too.
const unsigned kChannels = 16;  // 0x004B2BA0 refuses more than 0x10

struct Stream {
    volatile unsigned low;
    volatile unsigned high;
    unsigned table;
    unsigned channels;
    unsigned made_thread;
    unsigned made_caller;
    unsigned made_tick;
    volatile unsigned freed;
    unsigned freed_thread;
    unsigned freed_caller;
    unsigned freed_tick;
    volatile unsigned cursor[kChannels];
    volatile unsigned known;
};

// A video holds two or three of these, a speech stream one; sixty-four is
// many films and voices deep, and the oldest slot is the one reused.
const unsigned kStreams = 64;
Stream g_streams[kStreams];
volatile LONG g_next = 0;

// Lines about buffers made and freed: a handful per film, but the voices of
// a long session add up, and the log has to keep room for the finding.
const unsigned kLifeLines = 400;
volatile LONG g_life_lines = 0;

// Full reports are long; the first few are what the crash leaves behind, and
// after them a short line keeps counting.
const unsigned kFullReports = 6;
const unsigned kShortReports = 100;
volatile LONG g_reports = 0;

// Said out loud every minute, so that a quiet log is known to be a trap that
// ran and saw nothing rather than one that never ran.
volatile LONG g_checks = 0;
volatile LONG g_findings = 0;
volatile LONG g_unknown = 0;
unsigned g_told = 0;

bool Readable(unsigned address, unsigned size) {
    if (address < 0x10000u) {
        return false;
    }
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info,
                     sizeof info) != sizeof info) {
        return false;
    }
    if (info.State != MEM_COMMIT ||
        (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
        return false;
    }
    const unsigned start = reinterpret_cast<unsigned>(info.BaseAddress);
    return address >= start && address + size <= start + info.RegionSize;
}

unsigned WordAt(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}

unsigned Since(unsigned tick) { return GetTickCount() - tick; }

// A live buffer holding `address` wins over a freed one: the heap hands the
// same block to the next film, and the handle of the live stream is the one
// that is being asked about.
Stream* Find(unsigned address) {
    Stream* freed = nullptr;
    for (unsigned i = 0; i < kStreams; ++i) {
        Stream& s = g_streams[i];
        const unsigned low = s.low;
        if (low == 0 || address < low || address >= s.high) {
            continue;
        }
        if (s.freed == 0) {
            return &s;
        }
        freed = &s;
    }
    return freed;
}

// The channel a handle is, or -1 when it does not stand on an entry of the
// table.
int ChannelOf(const Stream& s, unsigned handle) {
    if (handle < s.table || ((handle - s.table) & 0xfu) != 0) {
        return -1;
    }
    const unsigned index = (handle - s.table) >> 4;
    return index < s.channels && index < kChannels ? static_cast<int>(index)
                                                   : -1;
}

void DumpWords(const char* label, unsigned base, unsigned from, unsigned to) {
    for (unsigned offset = from; offset < to; offset += 0x10) {
        unsigned words[4] = {0, 0, 0, 0};
        bool any = false;
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned at = base + offset + i * 4;
            if (offset + i * 4 < to && Readable(at, 4)) {
                words[i] = WordAt(at);
                any = true;
            }
        }
        if (!any) {
            LogError("  %s+0x%03x: не читается", label, offset);
            return;
        }
        LogError("  %s+0x%03x: %08x %08x %08x %08x", label, offset, words[0],
                 words[1], words[2], words[3]);
    }
}

void Report(const char* why, unsigned handle, unsigned cursor,
            const void* caller) {
    InterlockedIncrement(&g_findings);
    const LONG number = InterlockedIncrement(&g_reports);
    if (static_cast<unsigned>(number) > kFullReports + kShortReports) {
        return;
    }
    LogError("ловушка STRM #%ld: %s; ручка 0x%08x, курсор 0x%08x, поток %lu",
             number, why, handle, cursor, GetCurrentThreadId());
    if (static_cast<unsigned>(number) > kFullReports) {
        return;
    }
    DescribeAddress("  вызвал", caller);

    const Stream* const s = Find(handle);
    if (s == nullptr) {
        LogError("  ручка не лежит ни в одном буфере, размеченном 0x004B2BA0");
    } else {
        LogError("  буфер 0x%08x-0x%08x, таблица каналов 0x%08x, каналов %u",
                 s->low, s->high, s->table, s->channels);
        LogError("  размечен потоком %u %u мс назад, вызвал:", s->made_thread,
                 Since(s->made_tick));
        DescribeAddress("   ", reinterpret_cast<const void*>(s->made_caller));
        if (s->freed != 0) {
            LogError("  ОСВОБОЖДЁН потоком %u %u мс назад, вызвал:",
                     s->freed_thread, Since(s->freed_tick));
            DescribeAddress("   ",
                            reinterpret_cast<const void*>(s->freed_caller));
        }
        for (unsigned i = 0; i < s->channels && i < kChannels; ++i) {
            const unsigned entry = s->table + i * 0x10;
            if (!Readable(entry, 0x10)) {
                LogError("  канал %u: не читается", i + 1);
                continue;
            }
            LogError("  канал %u @0x%08x: %08x %08x %08x %08x; тень %s0x%08x",
                     i + 1, entry, WordAt(entry), WordAt(entry + 4),
                     WordAt(entry + 8), WordAt(entry + 12),
                     (s->known >> i) & 1u ? "" : "(не было) ", s->cursor[i]);
        }
        DumpWords("заголовок", s->low, 0x00, 0x80);
        DumpWords("заголовок", s->low, 0x170, 0x190);
        // The consumer table sits right before the channel table.
        if (Readable(s->low + 0x28, 8)) {
            const unsigned buffers = WordAt(s->low + 0x2c);
            if (buffers <= 0x10) {
                DumpWords("потребители", WordAt(s->low + 0x28), 0,
                          buffers * 12);
            }
        }
    }
    if (Readable(handle, 0x10)) {
        DumpWords("ручка", handle, 0, 0x10);
    }
    if (cursor != 0 && Readable(cursor & ~3u, 0x10)) {
        DumpWords("под курсором", cursor & ~3u, 0, 0x10);
    }
    unsigned here = 0;
    ScanStack(&here);
}

void Tally() {
    const unsigned minute = Since(g_armed) / 60000u;
    if (minute == g_told) {
        return;
    }
    g_told = minute;
    LogInfo("ловушка STRM: проверок %ld, находок %ld, ручек вне буферов %ld",
            g_checks, g_findings, g_unknown);
}

}  // namespace

void StartStreamTrap() {
    if (!StreamTrapEnabled()) {
        return;
    }
    g_armed = GetTickCount();
    g_told = 0;
    g_on = true;
    LogInfo("ловушка STRM взведена: буферы 0x004B2BA0, освобождения "
            "0x007F7F1E, курсоры 0x004B27D0/0x004B3030");
}

bool StreamTrapOn() { return g_on; }

void NoteStreamMade(void* block, int size, int channels, void* table,
                    const void* caller) {
    const unsigned low = reinterpret_cast<unsigned>(block);
    const unsigned high = low + static_cast<unsigned>(size);
    // Whatever the new buffer overlaps is gone from the heap already.
    for (unsigned i = 0; i < kStreams; ++i) {
        Stream& s = g_streams[i];
        if (s.low != 0 && s.low < high && low < s.high) {
            s.low = 0;
        }
    }
    const unsigned slot =
        static_cast<unsigned>(InterlockedIncrement(&g_next)) % kStreams;
    Stream& s = g_streams[slot];
    s.low = 0;
    s.high = high;
    s.table = reinterpret_cast<unsigned>(table);
    s.channels = static_cast<unsigned>(channels);
    s.made_thread = GetCurrentThreadId();
    s.made_caller = reinterpret_cast<unsigned>(caller);
    s.made_tick = GetTickCount();
    s.freed = 0;
    s.known = 0;
    for (unsigned i = 0; i < kChannels; ++i) {
        s.cursor[i] = 0;
    }
    s.low = low;

    if (static_cast<unsigned>(InterlockedIncrement(&g_life_lines)) <=
        kLifeLines) {
        LogInfo("STRM: буфер 0x%08x-0x%08x, каналов %d, таблица 0x%08x, "
                "поток %lu, вызвал 0x%08x",
                low, high, channels, s.table, GetCurrentThreadId(),
                s.made_caller);
    }
}

void NoteStreamFreed(void* block, const void* caller) {
    const unsigned low = reinterpret_cast<unsigned>(block);
    for (unsigned i = 0; i < kStreams; ++i) {
        Stream& s = g_streams[i];
        if (s.low != low || s.freed != 0) {
            continue;
        }
        s.freed_thread = GetCurrentThreadId();
        s.freed_caller = reinterpret_cast<unsigned>(caller);
        s.freed_tick = GetTickCount();
        s.freed = 1;
        if (static_cast<unsigned>(InterlockedIncrement(&g_life_lines)) <=
            kLifeLines) {
            LogInfo("STRM: буфер 0x%08x освобождён, поток %lu, вызвал 0x%08x",
                    low, GetCurrentThreadId(), s.freed_caller);
        }
    }
}

void NoteCursorStored(void* handle, const void* cursor) {
    const unsigned at = reinterpret_cast<unsigned>(handle);
    const unsigned value = reinterpret_cast<unsigned>(cursor);
    Stream* const s = Find(at);
    if (s == nullptr || s->freed != 0) {
        return;
    }
    const int channel = ChannelOf(*s, at);
    if (channel < 0) {
        return;
    }
    s->cursor[channel] = value;
    s->known = s->known | (1u << channel);
    if (value < s->low || value + 8 > s->high) {
        Report("законный писатель кладёт курсор вне буфера", at, value,
               __builtin_return_address(0));
    }
}

void CheckAdvanceEntry(void* handle, const void* caller) {
    InterlockedIncrement(&g_checks);
    Tally();
    const unsigned at = reinterpret_cast<unsigned>(handle);
    Stream* const s = Find(at);
    if (s == nullptr) {
        if (InterlockedIncrement(&g_unknown) <= 4) {
            Report("ручка вне известных буферов", at,
                   Readable(at + 0xc, 4) ? WordAt(at + 0xc) : 0, caller);
        }
        return;
    }
    if (s->freed != 0) {
        Report("ручка ОСВОБОЖДЁННОГО буфера", at,
               Readable(at + 0xc, 4) ? WordAt(at + 0xc) : 0, caller);
        return;
    }
    // A handle wholly inside a live buffer is readable without asking the
    // system: the buffer is the heap block this trap saw handed out. Asking
    // VirtualQuery on every Advance hung the main thread in ntdll under wine
    // 16 s into the intro (27 September 2026), so only a handle running past
    // the buffer's end is checked that way.
    if (at + 0x10 > s->high && !Readable(at, 0x10)) {
        Report("ручка не читается", at, 0, caller);
        return;
    }
    const unsigned header = WordAt(at);
    const unsigned remaining = WordAt(at + 8);
    const unsigned cursor = WordAt(at + 0xc);
    if (header != s->low) {
        Report("ручка указывает не на свой заголовок", at, cursor, caller);
        return;
    }
    if (remaining == 0) {
        return;
    }
    if (cursor < s->low || cursor + 8 > s->high) {
        Report("курсор вне буфера", at, cursor, caller);
        return;
    }
    const int channel = ChannelOf(*s, at);
    if (channel < 0 || ((s->known >> channel) & 1u) == 0) {
        return;
    }
    // A legitimate writer on another thread stores the field and its shadow
    // one after the other, and this check may fall between the two. Such a
    // window closes within a few instructions; a stray write never does.
    for (unsigned spin = 0; spin < 2000; ++spin) {
        if (s->cursor[channel] == WordAt(at + 0xc)) {
            return;
        }
        if (spin >= 1000) {
            Sleep(0);
        }
    }
    Report("курсор переписан не законным писателем", at, WordAt(at + 0xc),
           caller);
}

void ReportWalkOutside(void* handle, const void* cursor, const void* caller) {
    Report("обход кольца ушёл за буфер", reinterpret_cast<unsigned>(handle),
           reinterpret_cast<unsigned>(cursor), caller);
}

}  // namespace nfs
