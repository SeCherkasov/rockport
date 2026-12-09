#include <windows.h>

#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/string/byte_string.h"

// Разборы десяти замкнутых функций. Каждая из них ни разу никого не зовёт и
// никуда не уходит, поэтому стенд проверяет её ЦЕЛИКОМ: не «сошлось ли одно
// значение», а всё поведение на всех ветках сразу.
//
// Особый случай здесь один — привязки 0x006285F0. Она правит таблицу в .bss
// игры, а .bss за концом сырых данных секции, и MapImage её не открывает.
// Разбор снимает защиту сам, а перед вызовом оригинала возвращает таблицу в то
// же состояние, в каком её увидела наша реализация: иначе сравнивались бы
// разные входы.

namespace nfs::net {
const char* FindNamedValue_83a670(const char* text, const char* name);
int CopyNamedValue_83b210(const char* value, char* destination, int capacity,
                          const char* fallback);
void NFS_THISCALL ReadBits_78a3a0(void* self, unsigned* out, int count);
}  // namespace nfs::net

namespace nfs::audio {
void ZeroFill_822050(void* destination, int size);
}  // namespace nfs::audio

namespace nfs::frontend {
void NFS_THISCALL Construct_739a70(void* self, unsigned handle, int mode,
                                   unsigned char firstFlag,
                                   unsigned char secondFlag);
}  // namespace nfs::frontend

namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world

namespace nfs::init {
void NFS_THISCALL AssignBinding_6285f0(void* self, const void* context,
                                       const unsigned* value);
}  // namespace nfs::init

namespace nfs::str {
int ToLong(const char* text);
int CompareNoCaseN(const char* first, const char* second, int limit);
}  // namespace nfs::str

namespace {

// ------------------------------------------------------ 0x0083A670 --------

int FindNamedValueCase() {
    using Fn = const char*(const char*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083a670);

    // Обе стороны работают на одном буфере, поэтому указатели сравнимы прямо.
    static const char* const kTexts[] = {
        "",
        "=",
        "a=1",
        "A=1",
        "name=value",
        "NAME=value",
        "nAmE=value",
        "xname=value",
        "x name=value",
        "  name=value",
        "other=1 name=2",
        "other=1 xname=2 name=3",
        "other=1 name",
        "name",
        "name=",
        "namex=1 name=2",
        "n=1",
        "one=1 =2 name=3",          // пустое имя перед '=' — отказ целиком
        "one=1 na me=2 name=3",
        "\x80name=1",
        "name\x80=1",
        "n\xff=1",
        "aaa=1 aa=2 a=3",
        "name==value",
        " name=v",
        "namename=1",
    };
    static const char* const kNames[] = {
        "name", "NAME", "a", "n", "", "aa", "x", "\x80name", "namename",
    };

    int bad = 0;
    for (unsigned t = 0; t < sizeof(kTexts) / sizeof(kTexts[0]); ++t) {
        for (unsigned n = 0; n < sizeof(kNames) / sizeof(kNames[0]); ++n) {
            const char* const ours =
                nfs::net::FindNamedValue_83a670(kTexts[t], kNames[n]);
            const char* const theirs = original(kTexts[t], kNames[n]);
            char what[96];
            snprintf(what, sizeof(what), "find[%u,%u] \"%s\" / \"%s\"", t, n,
                     kTexts[t], kNames[n]);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // Ветки с нулями и с пустым именем.
    static const char* const kNullish[][2] = {
        {nullptr, "name"}, {"name=1", nullptr}, {nullptr, nullptr},
        {"name=1", ""},
    };
    for (unsigned i = 0; i < sizeof(kNullish) / sizeof(kNullish[0]); ++i) {
        const char* const ours = nfs::net::FindNamedValue_83a670(
            kNullish[i][0], kNullish[i][1]);
        const char* const theirs = original(kNullish[i][0], kNullish[i][1]);
        char what[48];
        snprintf(what, sizeof(what), "find null[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------ 0x0083B210 --------

int CopyNamedValueCase() {
    using Fn = int(const char*, char*, int, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083b210);

    static const char* const kValues[] = {
        "",
        " ",
        "value",
        "value rest",
        "\"quoted value\" rest",
        "\"\"",
        "%41%42%43",
        "%41 rest",
        "%%",
        "%%x",
        "%4",
        "%",
        "%zz",                  // не шестнадцатеричные — таблица даёт 0x80
        "%4z",
        "a%20b c",
        "\"a%20b c\" d",
        "abc\tdef",             // табуляция ниже пробела — конец значения
        "\"unterminated",
        "%00",
        "long-------------------------------value tail",
    };
    static const char* const kFallbacks[] = {nullptr, "", "fallback"};
    static const int kCapacities[] = {-1, 0, 1, 2, 3, 8, 64};

    int bad = 0;
    for (unsigned v = 0; v <= sizeof(kValues) / sizeof(kValues[0]); ++v) {
        const char* const value = v == 0 ? nullptr : kValues[v - 1];
        for (unsigned f = 0; f < sizeof(kFallbacks) / sizeof(kFallbacks[0]);
             ++f) {
            for (unsigned c = 0;
                 c <= sizeof(kCapacities) / sizeof(kCapacities[0]); ++c) {
                char mine[80], theirs_buffer[80];
                memset(mine, 0x5a, sizeof(mine));
                memset(theirs_buffer, 0x5a, sizeof(theirs_buffer));
                char* const to_mine = c == 0 ? nullptr : mine;
                char* const to_theirs = c == 0 ? nullptr : theirs_buffer;
                const int capacity = c == 0 ? 0 : kCapacities[c - 1];

                const int ours = nfs::net::CopyNamedValue_83b210(
                    value, to_mine, capacity, kFallbacks[f]);
                const int them =
                    original(value, to_theirs, capacity, kFallbacks[f]);
                char what[80];
                snprintf(what, sizeof(what), "copy[%u,%u,%u] ответ", v, f, c);
                bad += nfs::diff::CompareWords(what, &ours, &them,
                                               sizeof(ours));
                snprintf(what, sizeof(what), "copy[%u,%u,%u] буфер", v, f, c);
                bad += nfs::diff::CompareWords(what, mine, theirs_buffer,
                                               sizeof(mine));
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0078A3A0 --------

int ReadBitsCase() {
    using Fn = void NFS_THISCALL(void*, unsigned*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0078a3a0);

    static unsigned char mine[0x410], theirs[0x410];
    for (unsigned i = 0; i < sizeof(mine); ++i) {
        const unsigned char byte = static_cast<unsigned char>(i * 37u + 11u);
        mine[i] = byte;
        theirs[i] = byte;
    }

    static const int kPositions[] = {0, 1, 3, 7, 8, 9, 15, 16, 31, 63, 100,
                                     1000, 8000};
    static const int kCounts[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,
                                  9,  11, 15, 16, 17, 23, 24, 25, 31,
                                  32, 33, 40};

    int bad = 0;
    for (unsigned p = 0; p < sizeof(kPositions) / sizeof(kPositions[0]); ++p) {
        for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
            unsigned ours_out = 0xdeadbeefu, theirs_out = 0xdeadbeefu;
            *reinterpret_cast<int*>(mine + 0x404) = kPositions[p];
            *reinterpret_cast<int*>(theirs + 0x404) = kPositions[p];
            nfs::net::ReadBits_78a3a0(mine, &ours_out, kCounts[c]);
            original(theirs, &theirs_out, kCounts[c]);
            char what[64];
            snprintf(what, sizeof(what), "bits[%d,%d] слово", kPositions[p],
                     kCounts[c]);
            bad += nfs::diff::CompareWords(what, &ours_out, &theirs_out,
                                           sizeof(ours_out));
            snprintf(what, sizeof(what), "bits[%d,%d] позиция", kPositions[p],
                     kCounts[c]);
            bad += nfs::diff::CompareWords(what, mine + 0x404, theirs + 0x404,
                                           4);
            snprintf(what, sizeof(what), "bits[%d,%d] буфер", kPositions[p],
                     kCounts[c]);
            bad += nfs::diff::CompareWords(what, mine, theirs, 0x404);
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x007C64E0 --------

int CopyBoundedCase() {
    using Fn = char*(char*, const char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007c64e0);

    static const char* const kSources[] = {
        "", "a", "ab", "abc", "abcd", "abcde", "abcdefg", "abcdefgh",
        "abcdefghi", "the quick brown fox jumps over the lazy dog",
    };

    int bad = 0;
    // Смещения источника и приёмника гоняют обе выровненные ветки оригинала:
    // он идёт по четыре байта, пока указатели этому не мешают.
    for (unsigned so = 0; so < 4; ++so) {
        for (unsigned dof = 0; dof < 4; ++dof) {
            for (unsigned s = 0; s < sizeof(kSources) / sizeof(kSources[0]);
                 ++s) {
                for (unsigned n = 0; n <= 48; ++n) {
                    char src[64];
                    memset(src, 0x33, sizeof(src));
                    strcpy(src + so, kSources[s]);
                    char mine[80], theirs[80];
                    memset(mine, 0x5a, sizeof(mine));
                    memset(theirs, 0x5a, sizeof(theirs));
                    char* const a = nfs::str::bytes::CopyPadded(
                        mine + dof, src + so, n);
                    char* const b = original(theirs + dof, src + so, n);
                    const unsigned oa = static_cast<unsigned>(a - mine);
                    const unsigned ob = static_cast<unsigned>(b - theirs);
                    char what[72];
                    snprintf(what, sizeof(what), "strncpy[%u,%u,%u,%u] ответ",
                             so, dof, s, n);
                    bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
                    snprintf(what, sizeof(what), "strncpy[%u,%u,%u,%u] буфер",
                             so, dof, s, n);
                    bad += nfs::diff::CompareWords(what, mine, theirs,
                                                   sizeof(mine));
                }
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x00822050 --------

int ZeroFillCase() {
    using Fn = void(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00822050);

    int bad = 0;
    // Оригинал сперва подтягивает указатель до восьми, потом идёт кусками по
    // 0x20 и добирает хвост по 4/2/1 — восемь смещений и размеры до 0x50
    // проходят через каждую из этих веток.
    for (unsigned off = 0; off < 8; ++off) {
        for (int size = -3; size <= 0x50; ++size) {
            unsigned char mine[0x70], theirs[0x70];
            memset(mine, 0x5a, sizeof(mine));
            memset(theirs, 0x5a, sizeof(theirs));
            nfs::audio::ZeroFill_822050(mine + 8 + off, size);
            original(theirs + 8 + off, size);
            char what[64];
            snprintf(what, sizeof(what), "zero[%u,%d]", off, size);
            bad += nfs::diff::CompareWords(what, mine, theirs, sizeof(mine));
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x00739A70 --------

int Construct739a70Case() {
    using Fn = void NFS_THISCALL(void*, unsigned, int, unsigned char,
                                 unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x00739a70);

    static const int kModes[] = {0, 1, 5, 6, 7, -1, 0x10000};

    int bad = 0;
    for (unsigned m = 0; m < sizeof(kModes) / sizeof(kModes[0]); ++m) {
        static unsigned char mine[0x340], theirs[0x340];
        memset(mine, 0x5a, sizeof(mine));
        memset(theirs, 0x5a, sizeof(theirs));
        nfs::frontend::Construct_739a70(mine, 0x12345678u, kModes[m], 0xab,
                                       0xcd);
        original(theirs, 0x12345678u, kModes[m], 0xab, 0xcd);
        char what[48];
        snprintf(what, sizeof(what), "739a70[%d]", kModes[m]);
        bad += nfs::diff::CompareWords(what, mine, theirs, sizeof(mine));
    }
    return bad;
}

// ------------------------------------------------------ 0x004048C0 --------

int Construct4048c0Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004048c0);

    unsigned char mine[0x70], theirs[0x70];
    memset(mine, 0x5a, sizeof(mine));
    memset(theirs, 0x5a, sizeof(theirs));
    void* const a = nfs::world::Construct_4048c0(mine);
    void* const b = original(theirs);
    const unsigned oa = static_cast<unsigned>(
        reinterpret_cast<unsigned char*>(a) - mine);
    const unsigned ob = static_cast<unsigned>(
        reinterpret_cast<unsigned char*>(b) - theirs);
    int bad = nfs::diff::CompareWords("4048c0 ответ", &oa, &ob, sizeof(oa));
    bad += nfs::diff::CompareWords("4048c0 объект", mine, theirs,
                                   sizeof(mine));
    return bad;
}

// ------------------------------------------------------ 0x00460F80 --------

int ParseIntegerCase() {
    using Fn = int(const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00460f80);

    static const char* const kTexts[] = {
        "", "0", "1", "9", "10", "007", "2147483647", "-2147483648",
        "-1", "+1", "-", "+", "--1", "+-1", "12abc", "abc", " 12",
        "0x", "0x0", "0x1", "0xff", "0xFF", "0xfF", "0xdeadbeef",
        "0xg", "0x1g2", "0x@", "0X10", "0x10 ", "0x`", "0x{", "0x/",
        "0x:", "0xZ", "0xz", "1e5", "0b101", "\x80" "1", "1\x80" "2",
        "0x\x80" "1", "99999999999", "0x123456789abcdef0",
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        const int ours = nfs::str::ToLong(kTexts[i]);
        const int theirs = original(kTexts[i]);
        char what[64];
        snprintf(what, sizeof(what), "parse[%u] \"%s\"", i, kTexts[i]);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------ 0x00460E30 --------

int CompareNoCaseCase() {
    using Fn = int(const char*, const char*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00460e30);

    static const char* const kStrings[] = {
        "", "a", "A", "b", "ab", "AB", "abc", "ABC", "abd", "abcd",
        "a_", "a\x80", "Z", "z", "[", "{", "0", "aBcD",
    };
    static const int kLimits[] = {-1, 0, 1, 2, 3, 4, 100};

    int bad = 0;
    for (unsigned a = 0; a < sizeof(kStrings) / sizeof(kStrings[0]); ++a) {
        for (unsigned b = 0; b < sizeof(kStrings) / sizeof(kStrings[0]); ++b) {
            for (unsigned l = 0; l < sizeof(kLimits) / sizeof(kLimits[0]);
                 ++l) {
                const int ours = nfs::str::CompareNoCaseN(
                    kStrings[a], kStrings[b], kLimits[l]);
                const int theirs =
                    original(kStrings[a], kStrings[b], kLimits[l]);
                char what[80];
                snprintf(what, sizeof(what), "cmp[%u,%u,%d]", a, b,
                         kLimits[l]);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof(ours));
            }
        }
    }

    static const char* const kNullish[][2] = {
        {nullptr, nullptr}, {nullptr, "a"}, {"a", nullptr}, {nullptr, ""},
        {"", nullptr},
    };
    for (unsigned i = 0; i < sizeof(kNullish) / sizeof(kNullish[0]); ++i) {
        const int ours = nfs::str::CompareNoCaseN(
            kNullish[i][0], kNullish[i][1], 4);
        const int theirs = original(kNullish[i][0], kNullish[i][1], 4);
        char what[48];
        snprintf(what, sizeof(what), "cmp null[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------ 0x006285F0 --------

struct BindingInner {
    unsigned pad[2];
    unsigned mode;
};

struct BindingContext {
    unsigned pad;
    BindingInner* inner;
};

const unsigned kBindingTable = 0x0091f418u;
const unsigned kBindingBytes = 0x3dcu;   // девятнадцать записей по 0x34

// Раскладка входного состояния таблицы: у каждой записи четыре слота по три
// слова. Раскладка зависит от seed, чтобы прогон прошёл и по записям, где
// искомое значение уже лежит, и по пустым, и по чужим.
void FillTable(unsigned char* out, const unsigned* value, unsigned seed) {
    for (unsigned record = 0; record < 19; ++record) {
        unsigned char* const at = out + record * 0x34u;
        *reinterpret_cast<unsigned*>(at) = 0xa5000000u + record;
        for (unsigned slot = 0; slot < 4; ++slot) {
            unsigned* const words =
                reinterpret_cast<unsigned*>(at + 4 + slot * 12);
            const unsigned pick = (seed + record * 7u + slot * 3u) % 4u;
            if (pick == 0) {
                words[0] = 0;
                words[1] = 0;
                words[2] = 0;
            } else if (pick == 1) {
                words[0] = value[0];
                words[1] = value[1];
                words[2] = value[2];
            } else if (pick == 2) {
                words[0] = value[0];
                words[1] = value[1];
                words[2] = value[2] + 1u;   // почти совпало — не считается
            } else {
                words[0] = 0x1000u + record * 16u + slot;
                words[1] = 0x2000u + record;
                words[2] = 0x3000u + slot;
            }
        }
    }
}

int AssignBindingCase() {
    using Fn = void NFS_THISCALL(void*, const void*, const unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006285f0);

    unsigned char* const table = reinterpret_cast<unsigned char*>(
        static_cast<unsigned>(kBindingTable));
    DWORD was = 0;
    if (!VirtualProtect(table, kBindingBytes, PAGE_EXECUTE_READWRITE, &was)) {
        printf("  таблица привязок 0x0091F418 не открывается на запись\n");
        return 1;
    }

    static unsigned char mine_self[0x1850], theirs_self[0x1850];
    static unsigned char before[kBindingBytes];
    static unsigned char mine_table[kBindingBytes];

    static const unsigned kModes[] = {0, 1, 2, 3, 4};
    static const unsigned kIndexes[] = {0, 1, 9, 18};
    static const unsigned kCurrents[] = {0, 1, 2, 3};
    static const unsigned kValues[][3] = {
        {0, 0, 0},
        {1, 2, 3},
        {0x1000u, 0x2000u, 0x3000u},
        {0xffffffffu, 0, 0},
    };

    int bad = 0;
    for (unsigned m = 0; m < sizeof(kModes) / sizeof(kModes[0]); ++m) {
        for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
            for (unsigned c = 0; c < sizeof(kCurrents) / sizeof(kCurrents[0]);
                 ++c) {
                for (unsigned v = 0;
                     v < sizeof(kValues) / sizeof(kValues[0]); ++v) {
                    for (unsigned seed = 0; seed < 4; ++seed) {
                        BindingInner inner;
                        inner.pad[0] = 0;
                        inner.pad[1] = 0;
                        inner.mode = kModes[m];
                        BindingContext context;
                        context.pad = 0;
                        context.inner = &inner;

                        memset(mine_self, 0x5a, sizeof(mine_self));
                        memset(theirs_self, 0x5a, sizeof(theirs_self));
                        *reinterpret_cast<unsigned*>(mine_self + 0x1844) =
                            kCurrents[c];
                        *reinterpret_cast<unsigned*>(mine_self + 0x1848) =
                            kIndexes[i];
                        memcpy(theirs_self, mine_self, sizeof(mine_self));

                        FillTable(before, kValues[v], seed);

                        memcpy(table, before, kBindingBytes);
                        nfs::init::AssignBinding_6285f0(
                            mine_self, &context, kValues[v]);
                        memcpy(mine_table, table, kBindingBytes);

                        memcpy(table, before, kBindingBytes);
                        original(theirs_self, &context, kValues[v]);

                        char what[96];
                        snprintf(what, sizeof(what),
                                 "bind[m%u i%u c%u v%u s%u] таблица",
                                 kModes[m], kIndexes[i], kCurrents[c], v,
                                 seed);
                        bad += nfs::diff::CompareWords(what, mine_table,
                                                       table, kBindingBytes);
                        snprintf(what, sizeof(what),
                                 "bind[m%u i%u c%u v%u s%u] объект",
                                 kModes[m], kIndexes[i], kCurrents[c], v,
                                 seed);
                        bad += nfs::diff::CompareWords(what, mine_self,
                                                       theirs_self,
                                                       sizeof(mine_self));
                    }
                }
            }
        }
    }
    memset(table, 0, kBindingBytes);
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0083a670, "FindNamedValue_83a670", FindNamedValueCase);
NFS_DIFF_CASE(0x0083b210, "CopyNamedValue_83b210", CopyNamedValueCase);
NFS_DIFF_CASE(0x0078a3a0, "ReadBits_78a3a0", ReadBitsCase);
NFS_DIFF_CASE(0x007c64e0, "CopyBounded_7c64e0", CopyBoundedCase);
NFS_DIFF_CASE(0x00822050, "ZeroFill_822050", ZeroFillCase);
NFS_DIFF_CASE(0x00739a70, "Construct_739a70", Construct739a70Case);
NFS_DIFF_CASE(0x004048c0, "Construct_4048c0", Construct4048c0Case);
NFS_DIFF_CASE(0x00460f80, "ParseInteger_460f80", ParseIntegerCase);
NFS_DIFF_CASE(0x00460e30, "CompareNoCase_460e30", CompareNoCaseCase);
NFS_DIFF_CASE(0x006285f0, "AssignBinding_6285f0", AssignBindingCase);
