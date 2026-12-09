#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "case.h"

namespace nfs::memory {
int FormatEngine_462a80(void* sink, const char* format, char* args);
}

namespace {

using EngineFn = int(void*, const char*, char*);

struct Sink {
    char*         buffer;
    int           limit;
    unsigned char console;
    unsigned char unused[3];
    unsigned char level;
    unsigned char tail[3];
};

// The argument block both engines walk, laid out as a cdecl va_list.
struct Args {
    unsigned char data[1024];
    unsigned size = 0;
    Args& I(int value) { return Put(&value, 4); }
    Args& U(unsigned value) { return Put(&value, 4); }
    Args& L(long long value) { return Put(&value, 8); }
    Args& D(double value) { return Put(&value, 8); }
    Args& Bits(unsigned long long bits) { return Put(&bits, 8); }
    Args& P(const void* value) { return Put(&value, 4); }
    Args& Put(const void* from, unsigned bytes) {
        memcpy(data + size, from, bytes);
        size += bytes;
        return *this;
    }
};

// What 0x0045CC70 hands the text to when the switch at 0x0090E630 is on:
// the callback at 0x0090E634. It records every flush with its level and
// answers "handled", so neither the CRT printf nor OutputDebugStringA runs.
char g_log[8192];
unsigned g_logSize = 0;
int g_nTarget = 0;

char Report(int level, const char* text) {
    const int n = snprintf(g_log + g_logSize, sizeof g_log - g_logSize,
                           "<%d:%s>", level, text);
    if (n > 0) {
        g_logSize += static_cast<unsigned>(n);
        if (g_logSize >= sizeof g_log) { g_logSize = sizeof g_log - 1; }
    }
    return 1;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct Outcome {
    int answer;
    char dest[600];
    Sink sink;
    int nTarget;
    unsigned char ring[0x80];
    unsigned ringIndex;
    unsigned char level;
    char log[8192];
    unsigned logSize;
};

unsigned short g_controlWord = 0x027f;

void Run(EngineFn* engine, const char* format, const Args& args, int limit,
         bool nullBuffer, bool console, unsigned startIndex, Outcome* out) {
    memset(out, 0, sizeof *out);
    memset(out->dest, 0xcd, sizeof out->dest);
    // The console ring and its state, the same before each side.
    for (unsigned i = 0; i < 0x80; ++i) {
        Global<unsigned char>(0x0090df50u + i) =
            static_cast<unsigned char>(0x41 + i % 26);
    }
    Global<unsigned>(0x0090e654u) = startIndex;
    Global<unsigned char>(0x0090df08u) = 0x77;
    g_logSize = 0;
    g_log[0] = 0;
    g_nTarget = 0x5a5a5a5a;

    Args copy = args;
    out->sink.buffer = nullBuffer ? nullptr : out->dest;
    out->sink.limit = limit;
    out->sink.console = console ? 1 : 0;
    out->sink.unused[0] = 0x11;
    out->sink.unused[1] = 0x22;
    out->sink.unused[2] = 0x33;
    out->sink.level = 5;
    __asm__ volatile("fldcw %0" : : "m"(g_controlWord));
    out->answer = engine(&out->sink, format,
                         reinterpret_cast<char*>(copy.data));
    unsigned short restore = 0x027f;
    __asm__ volatile("fldcw %0" : : "m"(restore));
    if (out->sink.buffer != nullptr) {
        // Keep the pointer as an offset: the two sides write different
        // destinations.
        out->sink.buffer = reinterpret_cast<char*>(out->sink.buffer -
                                                   out->dest);
    }
    out->nTarget = g_nTarget;
    memcpy(out->ring, reinterpret_cast<void*>(0x0090df50u), 0x80);
    out->ringIndex = Global<unsigned>(0x0090e654u);
    out->level = Global<unsigned char>(0x0090df08u);
    memcpy(out->log, g_log, g_logSize + 1);
    out->logSize = g_logSize;
}

int g_cases = 0;
int g_bad = 0;
int g_printed = 0;

void One(const char* format, const Args& args, int limit = 500,
         bool nullBuffer = false, bool console = false,
         unsigned startIndex = 0) {
    static Outcome ours;
    static Outcome theirs;
    Run(reinterpret_cast<EngineFn*>(0x00462a80u), format, args, limit,
        nullBuffer, console, startIndex, &theirs);
    Run(&nfs::memory::FormatEngine_462a80, format, args, limit, nullBuffer,
        console, startIndex, &ours);
    ++g_cases;
    char label[160];
    snprintf(label, sizeof label, "cw %04x \"%s\" limit %d%s%s idx %u",
             g_controlWord, format, limit, nullBuffer ? " null" : "",
             console ? " console" : "", startIndex);
    int bad = 0;
    bad += nfs::diff::CompareWords(label, &ours.answer, &theirs.answer, 4);
    bad += nfs::diff::CompareWords(label, ours.dest, theirs.dest,
                                   sizeof ours.dest);
    bad += nfs::diff::CompareWords(label, &ours.sink, &theirs.sink,
                                   sizeof ours.sink);
    bad += nfs::diff::CompareWords(label, &ours.nTarget, &theirs.nTarget, 4);
    bad += nfs::diff::CompareWords(label, ours.ring, theirs.ring, 0x80);
    bad += nfs::diff::CompareWords(label, &ours.ringIndex, &theirs.ringIndex,
                                   4);
    bad += nfs::diff::CompareWords(label, &ours.level, &theirs.level, 1);
    bad += nfs::diff::CompareWords(label, &ours.logSize, &theirs.logSize, 4);
    bad += nfs::diff::CompareWords(label, ours.log, theirs.log,
                                   theirs.logSize + 1);
    if (bad != 0 && g_printed < 40) {
        ++g_printed;
        printf("      оригинал [%.*s] %d\n      наша     [%.*s] %d\n",
               theirs.answer > 0 && theirs.answer < 400 ? theirs.answer : 0,
               theirs.dest, theirs.answer,
               ours.answer > 0 && ours.answer < 400 ? ours.answer : 0,
               ours.dest, ours.answer);
    }
    if (getenv("PRINTF_SHOW") != nullptr) {
        printf("  [%s] -> [%.*s] %d %s\n", format,
               theirs.answer > 0 && theirs.answer < 400 ? theirs.answer : 0,
               theirs.dest, theirs.answer, theirs.log);
    }
    g_bad += bad;
}

// Format "%<flags><width><.prec><size><conv>".
void Spec(char* out, unsigned size, const char* flags, const char* width,
          const char* precision, const char* length, char conversion) {
    snprintf(out, size, "%%%s%s%s%s%c", flags, width, precision, length,
             conversion);
}

void Integers() {
    const int values[] = {0, 1, -1, 7, 42, -42, 255, 0x7fff, 0x8000, 65535,
                          123456789, -987654, INT_MIN, INT_MAX,
                          static_cast<int>(0xdeadbeefu), 1000, 999999};
    const char* flags[] = {"", "-", "+", " ", "#", "0", "$", "+0", "-+",
                           "#0", " 0", "-0", "$+", "#-"};
    const char* widths[] = {"", "1", "5", "12", "*"};
    const char* precisions[] = {"", ".0", ".3", ".10", ".*"};
    const char conversions[] = {'d', 'i', 'u', 'o', 'x', 'X', 'b', 'p'};
    char format[64];
    for (char conversion : conversions) {
        for (const char* flag : flags) {
            for (const char* width : widths) {
                for (const char* precision : precisions) {
                    Spec(format, sizeof format, flag, width, precision, "",
                         conversion);
                    for (int value : values) {
                        for (int star = 0; star < 2; ++star) {
                            Args args;
                            if (width[0] == '*') { args.I(star ? -8 : 8); }
                            if (precision[0] == '.' && precision[1] == '*') {
                                args.I(star ? -1 : 4);
                            }
                            args.I(value);
                            One(format, args);
                            if (width[0] != '*' && precision[1] != '*') {
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    // Sizes.
    const long long wide[] = {0, 1, -1, LLONG_MIN, LLONG_MAX,
                              0x123456789abcdef0ll, 1000000000000ll,
                              -1000000000000ll, 0xffffffffll};
    const char* sized[] = {"%I64d", "%I64u", "%I64x", "%I64X", "%I64o",
                           "%I64b", "%20I64d", "%-20I64x|", "%+I64d",
                           "%$I64d", "%.25I64d", "%4I64x", "%12I64X",
                           "%#I64x", "%#I64o", "%i64d", "%I64i"};
    for (const char* format2 : sized) {
        for (long long value : wide) {
            Args args;
            args.L(value).I(0x55);
            One(format2, args);
        }
    }
    const int words[] = {0, 1, -1, 0x12345678, 0x7fff, 0x8000, 0xffff,
                         static_cast<int>(0x80008000u), 0x10000};
    const char* shorts[] = {"%hd", "%hu", "%hx", "%hX", "%ho", "%hb",
                            "%4hx", "%2hx", "%8hx", "%#hx", "%+hd",
                            "%ld", "%lu", "%lx", "%I32d", "%Id", "%I6d",
                            "%hld", "%lhd", "%3x", "%1x", "%16x", "%9x",
                            "%2X", "%*x", "%4o", "%4b", "%4d"};
    for (const char* format2 : shorts) {
        for (int value : words) {
            Args args;
            if (strchr(format2, '*') != nullptr) { args.I(3); }
            args.I(value).I(0x66);
            One(format2, args);
        }
    }
}

void Floats() {
    const unsigned long long bits[] = {
        0x0000000000000000ull,   // 0.0
        0x8000000000000000ull,   // -0.0
        0x7ff8000000000000ull,   // NaN
        0xfff8000000000000ull,   // -NaN
        0x7ff0000000000001ull,   // SNaN
        0xfff0000000000001ull,   // -SNaN with the -inf high word
        0x7ff0000000000000ull,   // +Inf
        0xfff0000000000000ull,   // -Inf
        0x0000000000000001ull,   // smallest denormal
        0x000fffffffffffffull,   // largest denormal
        0x8000000000000001ull,   // negative denormal
        0x0010000000000000ull,   // smallest normal
    };
    const double values[] = {1.0, -1.0, 0.5, 2.5, 0.1, 1.5, 3.14159265358979,
                             9.9999, 99.95, 0.05, 0.0005, 0.00049999,
                             123.456, -123.456, 1e10, 1e15, 1.0e20,
                             123456789.987654321, 0.999999, 9.5, 10.0,
                             100.0, 1e-5, 1e-300, 1e308, -1e308,
                             1.7976931348623157e308, 2.2250738585072014e-308,
                             5e-324, 0.3, 0.7, 0.25, 0.125, 0.0625, 7.0,
                             1234567.891, 999.9995, 0.95, 0.995, 4.35,
                             2.675, 1e-7, 65536.0, 1.0 / 3.0, 2.0 / 3.0};
    const char* flags[] = {"", "-", "+", " ", "#", "0", "$", "+0", "#$",
                           "-+"};
    const char* widths[] = {"", "6", "15", "*"};
    const char* precisions[] = {"", ".0", ".1", ".3", ".6", ".10", ".15",
                                ".*"};
    const char conversions[] = {'f', 'e', 'E', 'g', 'G'};
    char format[64];
    for (char conversion : conversions) {
        for (const char* flag : flags) {
            for (const char* width : widths) {
                for (const char* precision : precisions) {
                    Spec(format, sizeof format, flag, width, precision, "",
                         conversion);
                    for (unsigned k = 0;
                         k < sizeof values / sizeof values[0] +
                                 sizeof bits / sizeof bits[0];
                         ++k) {
                        double value;
                        unsigned long long raw;
                        if (k < sizeof bits / sizeof bits[0]) {
                            raw = bits[k];
                            memcpy(&value, &raw, 8);
                        } else {
                            value = values[k - sizeof bits / sizeof bits[0]];
                            memcpy(&raw, &value, 8);
                        }
                        // %f of a huge value runs off the 64-byte buffer
                        // in the original too; keep %f to what fits.
                        const double magnitude = value < 0 ? -value : value;
                        if (conversion == 'f' && magnitude > 1e40 &&
                            magnitude == magnitude &&
                            magnitude != __builtin_inf()) {
                            continue;
                        }
                        Args args;
                        if (width[0] == '*') { args.I(-9); }
                        if (precision[1] == '*') { args.I(5); }
                        args.Bits(raw).I(0x77);
                        One(format, args);
                    }
                }
            }
        }
    }
}

const char* LongText() {
    static char text[400];
    for (unsigned i = 0; i < sizeof text - 1; ++i) {
        text[i] = static_cast<char>('a' + i % 26);
    }
    text[sizeof text - 1] = 0;
    return text;
}

void Strings() {
    const char* texts[] = {"", "x", "hello", "hello world, a longer one",
                           LongText(), nullptr,
                           reinterpret_cast<const char*>(0x10)};
    const char* formats[] = {"%s", "%10s", "%-10s|", "%.3s", "%.0s",
                             "%.*s", "%*s", "%*.*s", "%05s", "[%s]",
                             "%+s", "% s", "%#s", "%hs", "%ls"};
    for (const char* format : formats) {
        for (const char* text : texts) {
            Args args;
            if (strstr(format, "*.*") != nullptr) {
                args.I(-12).I(2);
            } else if (strchr(format, '*') != nullptr) {
                args.I(strstr(format, ".*") != nullptr ? 4 : 12);
            }
            args.P(text).I(0x33);
            One(format, args);
        }
    }
    const int chars[] = {'A', 0, -1, 0x141, ' '};
    const char* cformats[] = {"%c", "%5c", "%-5c|", "%05c", "%c%q",
                              "%3c%k", "%+c", "x%cy"};
    for (const char* format : cformats) {
        for (int c : chars) {
            Args args;
            args.I(c).I(0x44);
            One(format, args);
        }
    }
}

void Specials() {
    // %n and what an unknown conversion prints from the stale buffer.
    {
        Args args;
        args.P(&g_nTarget);
        One("abc%n", args);
        One("%n", args);
        One("%5n|", args);
    }
    {
        Args args;
        args.I(12345).P(&g_nTarget).I(9);
        One("%7d%nxyz%d", args);
    }
    {
        Args args;
        args.D(1.5);
        One("%.2f%k", args);
        One("%.2f%5k|", args);
        One("%e%q", args);
    }
    {
        // B C S t w y are conversions with no handler: they print the
        // buffer from its start with the length the last one left.
        Args args;
        args.D(1.5).D(-2.75).I('Q').D(12345.678).U(0x2a8000).P("abc");
        One("%.2f%y|%B|%e%S|%c%C|%10.3e%t|%z%w|%s%y", args);
        One("%5y|%-4B|%+.1f%5S", args);
        One("%$.2f%y", args);
        Args sizes;
        sizes.I(-5).I(6).I(7).I(8);
        One("%Ld|%Nd|%Fd|%Fx", sizes);
    }
    {
        Args args;
        args.I(-77);
        One("%d%y", args);
        One("%5k%d", args);
        One("%%%d%%", args);
        One("100%% %d", args);
        One("%", args);
        One("abc%", args);
        One("%-", args);
        One("%5", args);
        One("%.", args);
        One("%l", args);
        One("%I6", args);
        One("%I", args);
    }
    // 'z': 16.16 fixed point.
    const unsigned fixed[] = {0, 0x10000, 0x18000, 0x8000, 0xffff,
                              0x7fffffff, 0x80000000u, 0xffff0000u,
                              0x1999a, 0x9ffff, 0xfffff, 0x63fffe,
                              0x7ffffffe, 0x28000, 0x14000, 0xfffeffff,
                              0x0001, 0x00ff, 0x3fff};
    const char* zformats[] = {"%z", "%.0z", "%.1z", "%.2z", "%.4z", "%.6z",
                              "%10z", "%-10z|", "%+z", "% z", "%010z",
                              "%*.*z", "%$z", "%#z", "%.10z"};
    for (const char* format : zformats) {
        for (unsigned value : fixed) {
            Args args;
            if (strchr(format, '*') != nullptr) { args.I(9).I(3); }
            args.U(value).I(0x22);
            One(format, args);
        }
    }
    // 'v': two to four floats through bSPrintf.
    static const float vec[4] = {1.5f, -2.25f, 1000.125f, 0.001f};
    const char* vformats[] = {"%v2", "%v3", "%v4", "%v1", "%v5", "%v",
                              "%6.1v2", "%.4v3", "%12v4|", "%-v2|",
                              "a%v2b%dc"};
    for (const char* format : vformats) {
        Args args;
        args.P(vec).I(31);
        One(format, args);
        Args bad;
        bad.P(reinterpret_cast<const void*>(0x10)).I(32);
        One(format, bad);
    }
}

void Sinks() {
    // Truncation, a missing buffer, the console ring and its wrap.
    Args args;
    args.I(-123456).P("stringy").Bits(0x400921fb54442d18ull).I(0x1ffff);
    const char* format = "n=%-12d s=%10s f=%12.4f z=%8.3z tail";
    const int limits[] = {0, 1, 2, 5, 13, 20, 40, 100, 500};
    for (int limit : limits) {
        One(format, args, limit);
        One(format, args, limit, true);
    }
    const unsigned starts[] = {0, 1, 0x3f, 0x70, 0x7b, 0x7e};
    for (unsigned start : starts) {
        One(format, args, 500, false, true, start);
        One(format, args, 500, true, true, start);
        Args pad;
        pad.I(5);
        One("%0200d|%-150d|%150d", pad.I(6).I(7), 500, false, true, start);
        Args text;
        text.P(LongText());
        One("%s", text, 500, false, true, start);
        One("", text, 500, false, true, start);
    }
    // Long outputs into the buffer.
    Args pad;
    pad.I(1).I(2).I(3);
    One("%0200d|%-150d|%150d", pad);
    One("%0200d|%-150d|%150d", pad, 300);
    Args text;
    text.P(LongText()).P(LongText());
    One("%s%s", text);
}

int PrintfEngineCase() {
    // Imports the image does not have resolved in the stand.
    Global<void*>(0x0089018cu) = reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleA("kernel32.dll"), "IsBadReadPtr"));
    Global<void*>(0x0089017cu) = reinterpret_cast<void*>(GetProcAddress(
        GetModuleHandleA("kernel32.dll"), "QueryPerformanceCounter"));
    Global<float>(0x0090dd40u) = 1.0f;  // ticker ready: no bInitTicker
    Global<unsigned>(0x0090e630u) = 1u;
    Global<void*>(0x0090e634u) = reinterpret_cast<void*>(&Report);
    Global<unsigned char>(0x0090e638u) = 0;

    const unsigned short words[] = {0x027f, 0x007f, 0x037f};  // 53, 24, 64
    for (unsigned short word : words) {
        g_controlWord = word;
        Integers();
        Floats();
        Strings();
        Specials();
        Sinks();
    }
    printf("    разборов: %d\n", g_cases);
    return g_bad;
}

}  // namespace

NFS_DIFF_CASE(0x00462a80, "FormatEngine_462a80", PrintfEngineCase);
