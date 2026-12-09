#include <windows.h>

#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/net/parameters/parameter_slot.h"
#include "game/string/byte_string.h"
#include "game/string/escaped_fields.h"

// Разборы одиннадцати замкнутых функций. Ни одна из них никого не зовёт и
// никуда не уходит за пределы образа, поэтому стенд проверяет каждую ЦЕЛИКОМ:
// не «сошлось ли одно значение», а всё поведение на всех ветках сразу.
//
// Общее правило здесь одно и оно важнее остальных: там, где функция пишет в
// память, у двух сторон буферы РАЗНЫЕ и заполнены одинаково. Иначе вторая
// сторона получила бы на вход то, что оставила после себя первая, и сверка
// проверяла бы не то, что нужно. Указатели по той же причине сравниваются
// смещением от своего буфера — и отдельно тем, ноль ли ответ.

namespace nfs::math {
void Transpose4x4_4665b0(const void* source, void* destination);
}  // namespace nfs::math

namespace nfs::sim {
void* NFS_THISCALL ResetSlots_68a2d0(void* self);
}  // namespace nfs::sim

namespace nfs::frontend {
unsigned NFS_STDCALL MilestoneIconHashNative(unsigned key, int flag);
}  // namespace nfs::frontend

namespace nfs::net {
int ClassifySessionChannelNative(int channel, int kind);
int ParseDottedAddress_83fbb0(unsigned* address, int* first, int* second,
                              const char* text);
void ShuffleKeyState_85ad50(unsigned char* state, const unsigned char* key,
                            int keyLength, int rounds);
}  // namespace nfs::net

namespace {

// Два одинаково заполненных рабочих поля: одно нашей стороне, одно
// оригинальной. Всё, что функция пишет, пишется внутрь них.
struct Arena {
    unsigned char ours[0x1000];
    unsigned char theirs[0x1000];

    void Fill(unsigned char pattern) {
        memset(ours, pattern, sizeof ours);
        memset(theirs, pattern, sizeof theirs);
    }
    void Put(unsigned offset, const void* data, unsigned size) {
        memcpy(ours + offset, data, size);
        memcpy(theirs + offset, data, size);
    }
    int Compare(const char* what, unsigned offset, unsigned size) {
        return nfs::diff::CompareWords(what, ours + offset, theirs + offset,
                                       size);
    }
};

Arena g_arena;

// Указатель как ответ: сравнимо только смещение от своего буфера, и отдельно
// то, ноль ли ответ вообще.
int CompareResultPointer(const char* what, const void* ours,
                         const unsigned char* oursBase, const void* theirs,
                         const unsigned char* theirsBase) {
    const unsigned oursMark =
        ours == nullptr
            ? 0xffffffffu
            : static_cast<unsigned>(static_cast<const unsigned char*>(ours) -
                                    oursBase);
    const unsigned theirsMark =
        theirs == nullptr
            ? 0xffffffffu
            : static_cast<unsigned>(static_cast<const unsigned char*>(theirs) -
                                    theirsBase);
    return nfs::diff::CompareWords(what, &oursMark, &theirsMark,
                                   sizeof oursMark);
}

// ------------------------------------------------------ 0x004665B0 --------

int Transpose4x4Case() {
    using Fn = void(const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004665b0);

    // Смещение источника и приёмника внутри поля. Наложение здесь не
    // украшение: оригинал складывает шестнадцать слов на свой кадр ТОЛЬКО при
    // равенстве указателей, а при любом другом перекрытии идёт по источнику,
    // затирая его.
    struct Layout { unsigned source; unsigned destination; };
    static const Layout kLayouts[] = {
        {0x40, 0x100},   // врозь
        {0x40, 0x40},    // на месте
        {0x40, 0x44},    // приёмник на слово выше
        {0x44, 0x40},    // приёмник на слово ниже
        {0x40, 0x50},    // перекрытие на четыре слова
        {0x50, 0x40},
        {0x40, 0x7c},    // перекрытие в одно слово
        {0x100, 0x40},
    };

    int bad = 0;
    for (unsigned index = 0; index < sizeof kLayouts / sizeof kLayouts[0];
         ++index) {
        g_arena.Fill(0xa5);
        unsigned pattern[16];
        for (unsigned word = 0; word < 16u; ++word) {
            pattern[word] = 0x11110000u + word;
        }
        g_arena.Put(kLayouts[index].source, pattern, sizeof pattern);

        nfs::math::Transpose4x4_4665b0(
            g_arena.ours + kLayouts[index].source,
            g_arena.ours + kLayouts[index].destination);
        original(g_arena.theirs + kLayouts[index].source,
                 g_arena.theirs + kLayouts[index].destination);

        char what[64];
        snprintf(what, sizeof what, "transpose[%u] %02x->%02x", index,
                 kLayouts[index].source, kLayouts[index].destination);
        bad += g_arena.Compare(what, 0x20, 0x120);
    }
    return bad;
}

// ------------------------------------------------------ 0x0068A2D0 --------

int ResetSlotsCase() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068a2d0);

    static const unsigned char kPatterns[] = {0x00, 0xff, 0xcd, 0x5a};
    int bad = 0;
    for (unsigned index = 0; index < sizeof kPatterns; ++index) {
        g_arena.Fill(kPatterns[index]);
        void* const ours = nfs::sim::ResetSlots_68a2d0(g_arena.ours + 0x40);
        void* const theirs = original(g_arena.theirs + 0x40);

        char what[48];
        snprintf(what, sizeof what, "reset[%u] pattern %02x", index,
                 kPatterns[index]);
        bad += g_arena.Compare(what, 0x20, 0xc0);
        snprintf(what, sizeof what, "reset[%u] answer", index);
        bad += CompareResultPointer(what, ours, g_arena.ours, theirs,
                                    g_arena.theirs);
    }
    return bad;
}

// ------------------------------------------------------ 0x0056DEA0 --------

int MapKeyCase() {
    using Fn = unsigned NFS_STDCALL(unsigned, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056dea0);

    // Все двадцать четыре ключа, названные в дереве сравнений оригинала, — и
    // те одиннадцать, что дают ответ, и те тринадцать, что названы ради нуля.
    static const unsigned kKeys[] = {
        0x033fa23au, 0x1bf724e1u, 0x20f1aef3u, 0x2377e50du, 0x254230f5u,
        0x2cb7caf4u, 0x3fd1884du, 0x4d9777f1u, 0x4fc942cau, 0x5392e4fdu,
        0x7457eed4u, 0x755f7845u, 0x850a64bcu, 0x9201e1f4u, 0x9e3ebb78u,
        0x9f8e56ceu, 0xa61cac24u, 0xabdf316eu, 0xc8993341u, 0xca9afdf0u,
        0xcdf36fc2u, 0xe9a4423cu, 0xeb45f99du, 0xfd989a3au,
        0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu,
    };
    // Байт, а не слово: `neg al` смотрит на восемь младших бит, и 0x100 —
    // ровно тот случай, где «не ноль» как слово и «ноль» как байт расходятся.
    static const int kFlags[] = {0, 1, 2, 0x100, 0xff00, 0x1234ff, -1, 0x80};

    int bad = 0;
    for (unsigned key = 0; key < sizeof kKeys / sizeof kKeys[0]; ++key) {
        // Сосед по обе стороны от каждого ключа: границы дерева сравнений.
        for (int step = -1; step <= 1; ++step) {
            const unsigned probe = kKeys[key] + static_cast<unsigned>(step);
            for (unsigned flag = 0; flag < sizeof kFlags / sizeof kFlags[0];
                 ++flag) {
                const unsigned ours =
                    nfs::frontend::MilestoneIconHashNative(probe, kFlags[flag]);
                const unsigned theirs = original(probe, kFlags[flag]);
                char what[64];
                snprintf(what, sizeof what, "mapkey %08x flag %08x", probe,
                         static_cast<unsigned>(kFlags[flag]));
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof ours);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0078B8C0 --------

int ClassifyPairCase() {
    using Fn = int(int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0078b8c0);

    int bad = 0;
    for (int group = -2; group <= 6; ++group) {
        for (int value = -3; value <= 45; ++value) {
            const int ours = nfs::net::ClassifySessionChannelNative(value, group);
            const int theirs = original(value, group);
            char what[48];
            snprintf(what, sizeof what, "classify %d/%d", value, group);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    // Крайние значения отдельно: сравнения знаковые.
    static const int kEdges[] = {0x7fffffff, -0x7fffffff - 1, 0x10000};
    for (unsigned index = 0; index < sizeof kEdges / sizeof kEdges[0];
         ++index) {
        for (int group = 0; group <= 4; ++group) {
            const int ours =
                nfs::net::ClassifySessionChannelNative(kEdges[index], group);
            const int theirs = original(kEdges[index], group);
            char what[48];
            snprintf(what, sizeof what, "classify edge %d/%d", kEdges[index],
                     group);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x007D0BE0 --------

int AppendStringCase() {
    using Fn = char*(char*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007d0be0);

    static const char* const kHeads[] = {
        "", "a", "ab", "abc", "abcd", "abcde", "abcdefg", "0123456789ab",
    };
    static const char* const kTails[] = {
        "", "z", "yz", "xyz", "wxyz", "vwxyz", "uvwxyz", "0123456789abcdef",
    };

    int bad = 0;
    for (unsigned head = 0; head < sizeof kHeads / sizeof kHeads[0]; ++head) {
        for (unsigned tail = 0; tail < sizeof kTails / sizeof kTails[0];
             ++tail) {
            // Все четыре выравнивания приёмника против всех четырёх у
            // источника: обе быстрые ветки словного прохода.
            for (unsigned into = 0; into < 4u; ++into) {
                for (unsigned from = 0; from < 4u; ++from) {
                    g_arena.Fill(0x7e);
                    const unsigned destination = 0x40u + into;
                    const unsigned source = 0x200u + from;
                    g_arena.Put(destination, kHeads[head],
                                static_cast<unsigned>(strlen(kHeads[head])) + 1);
                    g_arena.Put(source, kTails[tail],
                                static_cast<unsigned>(strlen(kTails[tail])) + 1);

                    char* const ours = nfs::str::bytes::Append(
                        reinterpret_cast<char*>(g_arena.ours + destination),
                        reinterpret_cast<const char*>(g_arena.ours + source));
                    char* const theirs = original(
                        reinterpret_cast<char*>(g_arena.theirs + destination),
                        reinterpret_cast<const char*>(g_arena.theirs + source));

                    char what[96];
                    snprintf(what, sizeof what, "append \"%s\"+\"%s\" %u/%u",
                             kHeads[head], kTails[tail], into, from);
                    bad += g_arena.Compare(what, 0x20, 0x60);
                    snprintf(what, sizeof what, "append answer %u/%u %u/%u",
                             head, tail, into, from);
                    bad += CompareResultPointer(what, ours, g_arena.ours,
                                                theirs, g_arena.theirs);
                }
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0083B110 --------

int ParseEscapedQuadCase() {
    using Fn = unsigned(const char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083b110);

    static const char* const kTexts[] = {
        "",            // ноль в первом байте — запас
        " ",           // ровно пробел, <= 0x20 — запас
        "\x1f",        // ниже пробела — запас
        "!",           // первый годный символ
        "ABCD",
        "ABCDE",
        "ABC",
        "AB",
        "A",
        "A\x01""B",    // управляющий посреди — дальше всё пробелы
        "%41%42%43%44",
        "%41%42",
        "%4",
        "%",
        "%zz",         // не шестнадцатеричные: таблица даёт 0x80
        "%z1",
        "%1z",
        "%%",
        "%%%%",
        "%00%00%00%00",
        "%ff%FF%fF%Ff",
        "\x7f\x7f\x7f\x7f",
        "\x80\x81\xfe\xff",   // выше 0x7F: сравнение беззнаковое, это символы
        "a%20b",
        "%20%20%20%20",
        "\xff",
        "=%3d=%3d",
    };
    static const unsigned kFallbacks[] = {0u, 0xdeadbeefu, 0xffffffffu};

    int bad = 0;
    for (unsigned index = 0; index < sizeof kTexts / sizeof kTexts[0];
         ++index) {
        for (unsigned back = 0; back < sizeof kFallbacks / sizeof kFallbacks[0];
             ++back) {
            const unsigned ours = nfs::str::ReadEscapedQuad(
                kTexts[index], kFallbacks[back]);
            const unsigned theirs = original(kTexts[index], kFallbacks[back]);
            char what[80];
            snprintf(what, sizeof what, "quad[%u] fallback %08x", index,
                     kFallbacks[back]);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    for (unsigned back = 0; back < sizeof kFallbacks / sizeof kFallbacks[0];
         ++back) {
        const unsigned ours =
            nfs::str::ReadEscapedQuad(nullptr, kFallbacks[back]);
        const unsigned theirs = original(nullptr, kFallbacks[back]);
        char what[48];
        snprintf(what, sizeof what, "quad null fallback %08x",
                 kFallbacks[back]);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// ------------------------------------------------------ 0x0083FBB0 --------

int ParseDottedAddressCase() {
    using Fn = int(unsigned*, int*, int*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083fbb0);

    static const char* const kTexts[] = {
        "",
        " ",
        "   ",
        "\t\n 1.2.3.4",
        "1.2.3.4",
        "  1.2.3.4",
        "0.0.0.0",
        "0",
        "255.255.255.255",
        "256.1.1.1",         // октет за 255 — переносится вверх, не режется
        "999.999",
        "1.2.3.4.5",         // пятый октет выталкивает первый
        "1..2",
        ".",
        "....",
        "1.2.3.4:5",
        "1.2.3.4:",          // двоеточие без цифр всё равно ставит бит
        "1.2.3.4:5:6",
        "1.2.3.4::7",
        "1.2.3.4:5:6:7",
        "1.2.3.4:65535:65535",
        "1.2.3.4:99999999",
        ":",
        "::",
        ":1:2",
        "abc",
        "abc:1",
        "\x80",              // выше 0x7F: знаковое сравнение, конец разбора
        "1.2.3.4\x80:5",
        "1.2.3.4 :5",
        "0.0.0.0:0:0",
        "-1.2",
        "1.2.3.4:-5",
    };

    int bad = 0;
    for (unsigned index = 0; index < sizeof kTexts / sizeof kTexts[0];
         ++index) {
        for (int withSecond = 0; withSecond <= 1; ++withSecond) {
            unsigned oursAddress = 0x5a5a5a5au;
            unsigned theirsAddress = 0x5a5a5a5au;
            int oursFirst = -0x5a5a5a5a;
            int theirsFirst = -0x5a5a5a5a;
            int oursSecond = -0x3c3c3c3c;
            int theirsSecond = -0x3c3c3c3c;

            const int ours = nfs::net::ParseDottedAddress_83fbb0(
                &oursAddress, &oursFirst,
                withSecond != 0 ? &oursSecond : nullptr, kTexts[index]);
            const int theirs = original(&theirsAddress, &theirsFirst,
                                        withSecond != 0 ? &theirsSecond
                                                        : nullptr,
                                        kTexts[index]);

            char what[96];
            snprintf(what, sizeof what, "dotted[%u]%s answer", index,
                     withSecond != 0 ? "" : " (без третьего)");
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "dotted[%u] address", index);
            bad += nfs::diff::CompareWords(what, &oursAddress, &theirsAddress,
                                           sizeof oursAddress);
            snprintf(what, sizeof what, "dotted[%u] first", index);
            bad += nfs::diff::CompareWords(what, &oursFirst, &theirsFirst,
                                           sizeof oursFirst);
            snprintf(what, sizeof what, "dotted[%u] second", index);
            bad += nfs::diff::CompareWords(what, &oursSecond, &theirsSecond,
                                           sizeof oursSecond);
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0083C140 --------

int ExtractFieldCase() {
    using Fn = int(const char*, char*, int, const char*, int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083c140);

    static const char* const kTexts[] = {
        "",
        ",",
        "a",
        "a,b,c",
        "a,,c",
        ",b,c",
        "abc,def",
        "\"a b\",c",
        "\"a b\"",
        "\"\",x",
        "\"unterminated",
        "\"a\"\"b\",c",
        "a%20b,c",
        "%41%42%43,x",
        "a%%b,c",             // счёт и копия расходятся здесь, и это оригинал
        "%%",
        "%,x",
        "%z,x",
        "%zz,x",
        "%4",
        "a\tb,c",             // таб ниже '!' — конец поля без кавычек
        "\"a\tb\",c",         // в кавычках нижняя граница 0x20, таб всё равно ниже
        "a\x80""b,c",
        "one,two,three,four",
        "a,b",
    };
    static const char* const kFallbacks[] = {nullptr, "", "FALL"};
    static const int kCapacities[] = {-1, 0, 1, 2, 3, 5, 64};
    static const int kIndices[] = {-1, 0, 1, 2, 3, 7};
    static const int kSeparators[] = {',', 0, ' ', 0x80, -1, '"'};

    int bad = 0;
    for (unsigned index = 0; index < sizeof kTexts / sizeof kTexts[0];
         ++index) {
        for (unsigned back = 0;
             back < sizeof kFallbacks / sizeof kFallbacks[0]; ++back) {
            for (unsigned which = 0;
                 which < sizeof kIndices / sizeof kIndices[0]; ++which) {
                for (unsigned mark = 0;
                     mark < sizeof kSeparators / sizeof kSeparators[0];
                     ++mark) {
                    const nfs::str::EscapedFields fields(
                        kTexts[index], kSeparators[mark]);
                    // Сначала счётная ветка: приёмника нет.
                    const int oursCount = fields.Read(
                        kIndices[which], nullptr, 0, kFallbacks[back]);
                    const int theirsCount =
                        original(kTexts[index], nullptr, 0, kFallbacks[back],
                                 kIndices[which], kSeparators[mark]);
                    char what[128];
                    snprintf(what, sizeof what,
                             "field count \"%s\" back %u idx %d sep %d",
                             kTexts[index], back, kIndices[which],
                             kSeparators[mark]);
                    bad += nfs::diff::CompareWords(what, &oursCount,
                                                   &theirsCount,
                                                   sizeof oursCount);

                    for (unsigned room = 0;
                         room < sizeof kCapacities / sizeof kCapacities[0];
                         ++room) {
                        g_arena.Fill(0x3b);
                        const int ours = fields.Read(
                            kIndices[which],
                            reinterpret_cast<char*>(g_arena.ours + 0x40),
                            kCapacities[room], kFallbacks[back]);
                        const int theirs = original(
                            kTexts[index],
                            reinterpret_cast<char*>(g_arena.theirs + 0x40),
                            kCapacities[room], kFallbacks[back],
                            kIndices[which], kSeparators[mark]);
                        snprintf(what, sizeof what,
                                 "field \"%s\" back %u idx %d sep %d cap %d",
                                 kTexts[index], back, kIndices[which],
                                 kSeparators[mark], kCapacities[room]);
                        bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                                       sizeof ours);
                        snprintf(what, sizeof what,
                                 "field body \"%s\" idx %d sep %d cap %d",
                                 kTexts[index], kIndices[which],
                                 kSeparators[mark], kCapacities[room]);
                        bad += g_arena.Compare(what, 0x30, 0x40);
                    }
                }
            }
        }
    }

    // Отдельно нулевая строка: не найдено, дальше решает запас.
    const nfs::str::EscapedFields empty(nullptr, ',');
    for (unsigned back = 0; back < sizeof kFallbacks / sizeof kFallbacks[0];
         ++back) {
        for (unsigned room = 0;
             room < sizeof kCapacities / sizeof kCapacities[0]; ++room) {
            g_arena.Fill(0x3b);
            const int ours = empty.Read(
                0, reinterpret_cast<char*>(g_arena.ours + 0x40),
                kCapacities[room], kFallbacks[back]);
            const int theirs = original(
                nullptr, reinterpret_cast<char*>(g_arena.theirs + 0x40),
                kCapacities[room], kFallbacks[back], 0, ',');
            char what[80];
            snprintf(what, sizeof what, "field null back %u cap %d", back,
                     kCapacities[room]);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "field null body back %u cap %d", back,
                     kCapacities[room]);
            bad += g_arena.Compare(what, 0x30, 0x40);
        }
        const int oursCount = empty.Read(0, nullptr, 0, kFallbacks[back]);
        const int theirsCount =
            original(nullptr, nullptr, 0, kFallbacks[back], 0, ',');
        char what[64];
        snprintf(what, sizeof what, "field null count back %u", back);
        bad += nfs::diff::CompareWords(what, &oursCount, &theirsCount,
                                       sizeof oursCount);
    }
    return bad;
}

// ------------------------------------------------------ 0x0083A330 --------

int OpenNamedSlotCase() {
    using Fn = char*(char*, int, const char*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083a330);

    static const char* const kTexts[] = {
        "",
        "a",
        "=",                        // '=' в начале — отказ целиком
        "name",
        "name=",
        "name=1",
        "NAME=1",
        "nAmE=1",
        "name=1 other=2",
        "other=2 name=1",
        "other=2 name=1 third=3",
        "xname=1 name=2",           // хвост длинного имени не считается
        "namex=1 name=2",
        "name=1 name=2",
        "one=1 =2 name=3",          // пустое имя перед '=' — отказ
        " name=1",
        "  name=1  ",
        "name=1\n",
        "name=1\nother=2",
        "name=1\x01\x02other=2",
        "aaa=1 aa=2 a=3",
        "n=1",
        "name==1 x=2",
        "name=1 ",
        "\nname=1",
        "abc",
        "abc def",
        "name=very long value here x=1",
    };
    static const char* const kNames[] = {
        nullptr, "", "name", "NAME", "a", "n", "x", "aa", "namename",
    };
    static const int kCapacities[] = {-1, 0, 1, 2, 8, 12, 16, 20, 32, 64, 256};
    static const int kValueLengths[] = {0, 1, 4, 40};

    int bad = 0;
    for (unsigned index = 0; index < sizeof kTexts / sizeof kTexts[0];
         ++index) {
        for (unsigned name = 0; name < sizeof kNames / sizeof kNames[0];
             ++name) {
            for (unsigned room = 0;
                 room < sizeof kCapacities / sizeof kCapacities[0]; ++room) {
                for (unsigned width = 0;
                     width < sizeof kValueLengths / sizeof kValueLengths[0];
                     ++width) {
                    g_arena.Fill(0x2b);
                    g_arena.Put(
                        0x40, kTexts[index],
                        static_cast<unsigned>(strlen(kTexts[index])) + 1);

                    char* const ours = nfs::net::ReserveParameterSlot(
                        reinterpret_cast<char*>(g_arena.ours + 0x40),
                        kCapacities[room], kNames[name], kValueLengths[width]);
                    char* const theirs = original(
                        reinterpret_cast<char*>(g_arena.theirs + 0x40),
                        kCapacities[room], kNames[name], kValueLengths[width]);

                    char what[144];
                    snprintf(what, sizeof what,
                             "slot \"%s\" name %u cap %d width %d",
                             kTexts[index], name, kCapacities[room],
                             kValueLengths[width]);
                    bad += g_arena.Compare(what, 0x30, 0x60);
                    snprintf(what, sizeof what,
                             "slot answer \"%s\" name %u cap %d width %d",
                             kTexts[index], name, kCapacities[room],
                             kValueLengths[width]);
                    bad += CompareResultPointer(what, ours, g_arena.ours,
                                                theirs, g_arena.theirs);
                }
            }
        }
    }

    // Нулевая строка отдельно: ответ ноль и ничего не пишется.
    for (unsigned name = 0; name < sizeof kNames / sizeof kNames[0]; ++name) {
        char* const ours =
            nfs::net::ReserveParameterSlot(nullptr, 64, kNames[name], 0);
        char* const theirs = original(nullptr, 64, kNames[name], 0);
        char what[48];
        snprintf(what, sizeof what, "slot null text, name %u", name);
        bad += CompareResultPointer(what, ours, nullptr, theirs, nullptr);
    }
    return bad;
}

// ------------------------------------------------------ 0x0085AD50 --------

int ShuffleKeyStateCase() {
    using Fn = void(unsigned char*, const unsigned char*, int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0085ad50);

    static const unsigned char kKey[] = {
        0x00, 0x01, 0x7f, 0x80, 0xff, 0x41, 0x42, 0x43,
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    };
    static const int kLengths[] = {-1, 0, 1, 2, 3, 5, 7, 8, 16};
    static const int kRounds[] = {-1, 0, 1, 2, 3, 5};

    int bad = 0;
    for (unsigned length = 0; length < sizeof kLengths / sizeof kLengths[0];
         ++length) {
        for (unsigned rounds = 0; rounds < sizeof kRounds / sizeof kRounds[0];
             ++rounds) {
            g_arena.Fill(0xc7);
            nfs::net::ShuffleKeyState_85ad50(g_arena.ours + 0x40, kKey,
                                                 kLengths[length],
                                                 kRounds[rounds]);
            original(g_arena.theirs + 0x40, kKey, kLengths[length],
                     kRounds[rounds]);

            char what[64];
            snprintf(what, sizeof what, "shuffle len %d rounds %d",
                     kLengths[length], kRounds[rounds]);
            // Сама таблица, два байта индексов над ней и поле вокруг.
            bad += g_arena.Compare(what, 0x30, 0x130);
        }
    }
    return bad;
}

// ------------------------------------------------------ 0x0049FF90 --------

int GatherRowsCase() {
    using Fn = void NFS_THISCALL(void*, unsigned*, const unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0049ff90);

    // Объект: счёт по +0x08, боковой массив по +0x0C, записи по 0x70 с +0x10.
    static const int kCounts[] = {-1, 0, 1, 2, 3, 32, 33, 40};

    static unsigned char object[0x10 + 40 * 0x70];
    static unsigned side[40];
    static unsigned mask[2];

    int bad = 0;
    for (unsigned count = 0; count < sizeof kCounts / sizeof kCounts[0];
         ++count) {
        for (int withSide = 0; withSide <= 1; ++withSide) {
            for (int shape = 0; shape < 4; ++shape) {
                for (unsigned word = 0; word < sizeof object; ++word) {
                    object[word] = static_cast<unsigned char>(word * 7u + 3u);
                }
                for (unsigned entry = 0; entry < 40u; ++entry) {
                    side[entry] = 0xf0000000u + entry;
                }
                mask[0] = shape == 0 ? 0u
                          : shape == 1 ? 0xffffffffu
                          : shape == 2 ? 0x00000005u
                                       : 0xaaaaaaaau;
                mask[1] = shape == 2 ? 0x00000002u : ~mask[0];

                *reinterpret_cast<int*>(object + 8) = kCounts[count];
                *reinterpret_cast<unsigned**>(object + 0x0c) =
                    withSide != 0 ? side : nullptr;

                g_arena.Fill(0x6d);
                nfs::anim::SkeletonPose::GetStillPose(
                    object, reinterpret_cast<unsigned*>(g_arena.ours + 0x40),
                    shape == 0 && withSide == 0 ? nullptr : mask);
                original(object,
                         reinterpret_cast<unsigned*>(g_arena.theirs + 0x40),
                         shape == 0 && withSide == 0 ? nullptr : mask);

                char what[80];
                snprintf(what, sizeof what, "gather count %d side %d shape %d",
                         kCounts[count], withSide, shape);
                bad += g_arena.Compare(what, 0x30, 0xc00);
            }
            // И отдельно — совсем без маски, при обоих видах бокового массива.
            for (unsigned word = 0; word < sizeof object; ++word) {
                object[word] = static_cast<unsigned char>(word * 13u + 5u);
            }
            *reinterpret_cast<int*>(object + 8) = kCounts[count];
            *reinterpret_cast<unsigned**>(object + 0x0c) =
                withSide != 0 ? side : nullptr;

            g_arena.Fill(0x6d);
            nfs::anim::SkeletonPose::GetStillPose(
                object, reinterpret_cast<unsigned*>(g_arena.ours + 0x40),
                nullptr);
            original(object, reinterpret_cast<unsigned*>(g_arena.theirs + 0x40),
                     nullptr);
            char what[64];
            snprintf(what, sizeof what, "gather count %d side %d no mask",
                     kCounts[count], withSide);
            bad += g_arena.Compare(what, 0x30, 0xc00);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004665b0, "Transpose4x4_4665b0", Transpose4x4Case);
NFS_DIFF_CASE(0x0068a2d0, "ResetSlots_68a2d0", ResetSlotsCase);
NFS_DIFF_CASE(0x0056dea0, "MapKey_56dea0", MapKeyCase);
NFS_DIFF_CASE(0x0078b8c0, "ClassifyPair_78b8c0", ClassifyPairCase);
NFS_DIFF_CASE(0x007d0be0, "AppendString_7d0be0", AppendStringCase);
NFS_DIFF_CASE(0x0083b110, "ParseEscapedQuad_83b110", ParseEscapedQuadCase);
NFS_DIFF_CASE(0x0083fbb0, "ParseDottedAddress_83fbb0", ParseDottedAddressCase);
NFS_DIFF_CASE(0x0083c140, "ExtractField_83c140", ExtractFieldCase);
NFS_DIFF_CASE(0x0083a330, "OpenNamedSlot_83a330", OpenNamedSlotCase);
NFS_DIFF_CASE(0x0085ad50, "ShuffleKeyState_85ad50", ShuffleKeyStateCase);
NFS_DIFF_CASE(0x0049ff90, "EAGL4Anim_Skeleton_GetStillPose", GatherRowsCase);
