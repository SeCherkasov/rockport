#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/string/byte_string.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"

// Разборы четырнадцатой партии. Двадцать пять из сорока пяти подмен считают
// или переставляют указатели и ничего, кроме образа и собственной памяти, не
// трогают — их и сверяем.
//
// Чего здесь нет и почему: 0x00425200 и 0x0081C131 читают таблицы, которых в
// образе ещё нет (заполняются загрузчиком), а 0x0056E320 и 0x00723C90 ходят
// через рантайм-указатели — их можно подставить, но подставленный указатель
// проверяет наш же разбор, а не оригинал.

namespace nfs::math {
void CrossProduct_444dc0(const float* a, const float* b, float* out);
float LengthOf_410180(const float* v);
float Clamp_401d70(float value, float low, float high);
float RandomScaledFrom_45d9e0(float scale, unsigned* state);
}  // namespace nfs::math

namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned mask);
unsigned BitOfIndex_573020(unsigned index);
unsigned NFS_STDCALL TokenFor_56e090(unsigned index);
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source);
void* NFS_THISCALL SplitBytes_5b2d50(void* self, unsigned value);
void* NFS_THISCALL Construct_588100(void* self, unsigned argument);
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
void* NFS_THISCALL RecordAt_56ecf0(void* self, int index);
}  // namespace nfs::frontend

namespace nfs::net {
unsigned MaskOfName_83ad80(const char* text, unsigned fallback);
unsigned PackVersion_83af60(const char* text, unsigned fallback);
int Field18_83e390(const void* self);
unsigned SelectedWord_835b40(const void* self);
void* Store3_83e3e0(void* self, unsigned a, unsigned b, unsigned c);
unsigned Store4_84b560(void* self, unsigned a, unsigned b, unsigned c,
                       unsigned d);
}  // namespace nfs::net

namespace nfs::audio {
void* NFS_THISCALL FindKey_48eb40(void* self, unsigned key);
void* NFS_THISCALL PushFront_81962e(void* self, void* node);
void NFS_THISCALL Unlink_819648(void* self, void* node);
void* NFS_THISCALL BlockAt40_4b1d60(void* self, unsigned* size);
}  // namespace nfs::audio

namespace nfs::message {
void NFS_THISCALL Advance_633d90(void* self);
void** NFS_THISCALL Current_633dc0(void* self, void** out);
}  // namespace nfs::message

namespace nfs::render {
void NFS_THISCALL RaiseFlags_503c30(void* self);
void NFS_THISCALL ClearFlags_503c50(void* self);
unsigned NFS_THISCALL ClearPair_4ff180(void* self);
}  // namespace nfs::render

namespace nfs::ai {
unsigned NFS_THISCALL NextValue_627320(void* self);
}  // namespace nfs::ai

namespace {

// ------------------------------------------------------------ математика

int CrossProductCase() {
    using Fn = void(const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00444dc0);

    static const float kVectors[][4] = {
        {1.0f, 0.0f, 0.0f, 7.0f},
        {0.0f, 1.0f, 0.0f, -1.5f},
        {3.0f, -4.0f, 5.0f, 0.0f},
        {1e-20f, 1e20f, -1e-20f, 2.0f},
        {0.0f, 0.0f, 0.0f, 9.0f},
        {-0.0f, 1.0f, -0.0f, 0.5f},
    };
    const unsigned n = sizeof(kVectors) / sizeof(kVectors[0]);

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned j = 0; j < n; ++j) {
            float ours[4] = {0.25f, 0.5f, 0.75f, 1.25f};
            float theirs[4] = {0.25f, 0.5f, 0.75f, 1.25f};
            nfs::math::CrossProduct_444dc0(kVectors[i], kVectors[j], ours);
            original(kVectors[i], kVectors[j], theirs);
            char what[64];
            snprintf(what, sizeof(what), "cross[%u,%u]", i, j);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
        }
    }

    // Вызов на месте: результат совпадает с первым аргументом, потом со
    // вторым. Оригинал вычитывает оба до первой записи, и это надо повторить.
    for (unsigned i = 0; i < n; ++i) {
        float ours[4], theirs[4];
        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::CrossProduct_444dc0(ours, kVectors[(i + 1) % n], ours);
        original(theirs, kVectors[(i + 1) % n], theirs);
        char what[64];
        snprintf(what, sizeof(what), "cross alias a[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);

        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::CrossProduct_444dc0(kVectors[(i + 1) % n], ours, ours);
        original(kVectors[(i + 1) % n], theirs, theirs);
        snprintf(what, sizeof(what), "cross alias b[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);

        // И оба разом.
        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::CrossProduct_444dc0(ours, ours, ours);
        original(theirs, theirs, theirs);
        snprintf(what, sizeof(what), "cross alias all[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int LengthCase() {
    using Fn = float(const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00410180);

    static const float kVectors[][3] = {
        {0.0f, 0.0f, 0.0f},
        {3.0f, 4.0f, 0.0f},
        {1.0f, 1.0f, 1.0f},
        {-2.5f, 7.25f, -0.125f},
        {1e18f, 1e18f, 1e18f},
        {1e-20f, 0.0f, 0.0f},
        {-0.0f, -0.0f, -0.0f},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kVectors) / sizeof(kVectors[0]); ++i) {
        const float ours = nfs::math::LengthOf_410180(kVectors[i]);
        const float theirs = original(kVectors[i]);
        char what[64];
        snprintf(what, sizeof(what), "length[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

int ClampCase() {
    using Fn = float(float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401d70);

    static const float kValues[] = {
        -1e30f, -1.0f, -0.0f, 0.0f, 0.5f, 1.0f, 1e30f,
    };
    const unsigned n = sizeof(kValues) / sizeof(kValues[0]);

    int bad = 0;
    for (unsigned a = 0; a < n; ++a) {
        for (unsigned b = 0; b < n; ++b) {
            for (unsigned c = 0; c < n; ++c) {
                const float ours =
                    nfs::math::Clamp_401d70(kValues[a], kValues[b], kValues[c]);
                const float theirs =
                    original(kValues[a], kValues[b], kValues[c]);
                char what[64];
                snprintf(what, sizeof(what), "clamp[%u,%u,%u]", a, b, c);
                bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
            }
        }
    }
    return bad;
}

int RandomScaledFromCase() {
    using Fn = float(float, unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045d9e0);

    static const unsigned kSeeds[] = {
        0u, 1u, 0x1d872b41u, 0xffffffffu, 0x80000000u, 0x7fffffffu,
    };
    static const float kScales[] = {0.0f, 1.0f, -1.0f, 1e30f, 65536.0f};

    int bad = 0;
    for (unsigned s = 0; s < sizeof(kSeeds) / sizeof(kSeeds[0]); ++s) {
        for (unsigned k = 0; k < sizeof(kScales) / sizeof(kScales[0]); ++k) {
            unsigned ours_state = kSeeds[s];
            unsigned theirs_state = kSeeds[s];
            const float ours =
                nfs::math::RandomScaledFrom_45d9e0(kScales[k], &ours_state);
            const float theirs = original(kScales[k], &theirs_state);
            char what[64];
            snprintf(what, sizeof(what), "scaledfrom[%u,%u]", s, k);
            bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
            bad += nfs::diff::CompareWords("scaledfrom state", &ours_state,
                                           &theirs_state, sizeof(ours_state));
        }
    }
    return bad;
}

// ------------------------------------------------------------------ биты

int BitsCase() {
    using IndexFn = int(unsigned);
    using BitFn = unsigned(unsigned);
    using TokenFn = unsigned NFS_STDCALL(unsigned);
    IndexFn* const index_original = nfs::OriginalAt<IndexFn>(0x00572ff0);
    BitFn* const bit_original = nfs::OriginalAt<BitFn>(0x00573020);
    TokenFn* const token_original = nfs::OriginalAt<TokenFn>(0x0056e090);

    int bad = 0;
    for (unsigned m = 0; m < 256u; ++m) {
        const int ours = nfs::frontend::IndexOfBit_572ff0(m);
        const int theirs = index_original(m);
        char what[64];
        snprintf(what, sizeof(what), "indexofbit[%u]", m);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    // Верхние биты в маске игнорируются — оригинал смотрит только на al.
    for (unsigned m = 0xfffffff0u; m != 0u; ++m) {
        const int ours = nfs::frontend::IndexOfBit_572ff0(m);
        const int theirs = index_original(m);
        bad += nfs::diff::CompareWords("indexofbit high", &ours, &theirs,
                                       sizeof(ours));
    }
    for (unsigned i = 0; i < 20u; ++i) {
        const unsigned ours = nfs::frontend::BitOfIndex_573020(i);
        const unsigned theirs = bit_original(i);
        char what[64];
        snprintf(what, sizeof(what), "bitofindex[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    for (unsigned i = 0; i < 20u; ++i) {
        const unsigned ours = nfs::frontend::TokenFor_56e090(i);
        const unsigned theirs = token_original(i);
        char what[64];
        snprintf(what, sizeof(what), "token[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

// --------------------------------------------------------------- строки

int MaskOfNameCase() {
    using Fn = unsigned(const char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083ad80);

    static const char* const kNames[] = {
        "",  "@",  "A",  "Z",  "0",  "3",  "-",  "ABC", "A0-Z",
        "a", "AB!CD", "@@@", "4", "\x7f", "ZZZZZZ",
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i) {
        const unsigned ours = nfs::net::MaskOfName_83ad80(kNames[i], 0x1234u);
        const unsigned theirs = original(kNames[i], 0x1234u);
        char what[64];
        snprintf(what, sizeof(what), "maskofname[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    const unsigned ours_null = nfs::net::MaskOfName_83ad80(nullptr, 0x1234u);
    const unsigned theirs_null = original(nullptr, 0x1234u);
    bad += nfs::diff::CompareWords("maskofname null", &ours_null, &theirs_null,
                                   sizeof(ours_null));
    return bad;
}

int PackVersionCase() {
    using Fn = unsigned(const char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083af60);

    static const char* const kTexts[] = {
        "",       "1",        "1.2",     "1.2.3",  "1.2.3.4",
        "0.0.0.0", "255.255.255.255", "999",  "1.2.3.4.5",
        ".",      "..",       "1..2",    "12a34",  "300.1",
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        const unsigned ours = nfs::net::PackVersion_83af60(kTexts[i], 0xdeadu);
        const unsigned theirs = original(kTexts[i], 0xdeadu);
        char what[64];
        snprintf(what, sizeof(what), "packversion[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    const unsigned ours_null = nfs::net::PackVersion_83af60(nullptr, 0xdeadu);
    const unsigned theirs_null = original(nullptr, 0xdeadu);
    bad += nfs::diff::CompareWords("packversion null", &ours_null, &theirs_null,
                                   sizeof(ours_null));
    return bad;
}

int WideCopyCase() {
    using Fn = void(unsigned short*, const unsigned short*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b37c0);

    static const unsigned short kEmpty[] = {0};
    static const unsigned short kOne[] = {0x41, 0};
    static const unsigned short kMany[] = {0x41, 0xffff, 0x1234, 0x8000, 0};
    static const unsigned short* const kSources[] = {kEmpty, kOne, kMany,
                                                     nullptr};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kSources) / sizeof(kSources[0]); ++i) {
        unsigned short ours[16], theirs[16];
        memset(ours, 0x5a, sizeof(ours));
        memset(theirs, 0x5a, sizeof(theirs));
        nfs::frontend::WideCopy_5b37c0(ours, kSources[i]);
        original(theirs, kSources[i]);
        char what[64];
        snprintf(what, sizeof(what), "widecopy[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    // Нулевой приёмник: обе стороны обязаны выйти, не тронув память.
    nfs::frontend::WideCopy_5b37c0(nullptr, kMany);
    original(nullptr, kMany);
    return bad;
}

int CompareCase() {
    using Fn = int(const char*, const char*);
    Fn* const nocase = nfs::OriginalAt<Fn>(0x00846110);
    Fn* const plain = nfs::OriginalAt<Fn>(0x007d1120);

    static const char* const kTexts[] = {
        "", "a", "A", "ab", "AB", "abc", "ABC", "abd", "b", "Z", "z",
        "\x80", "\xff", "a\x80", "aaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaab",
        "0", "@", "[",
    };
    const unsigned n = sizeof(kTexts) / sizeof(kTexts[0]);

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned j = 0; j < n; ++j) {
            const int ours_n =
                nfs::net::ProtocolAscii::CompareNoCaseStack(kTexts[i], kTexts[j]);
            const int theirs_n = nocase(kTexts[i], kTexts[j]);
            char what[64];
            snprintf(what, sizeof(what), "nocase[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, &ours_n, &theirs_n,
                                           sizeof(ours_n));

            const int ours_p = nfs::str::bytes::Compare(kTexts[i], kTexts[j]);
            const int theirs_p = plain(kTexts[i], kTexts[j]);
            snprintf(what, sizeof(what), "strcmp[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, &ours_p, &theirs_p,
                                           sizeof(ours_p));
        }
    }
    // Тот же текст по разным адресам выравнивания: у оригинала на этом
    // ветвится весь разбор четвёрками.
    char buffer[32];
    memset(buffer, 0, sizeof(buffer));
    for (unsigned shift = 0; shift < 4u; ++shift) {
        char* const text = buffer + shift;
        memcpy(text, "hello", 6);
        const int ours = nfs::str::bytes::Compare(text, "hello");
        const int theirs = plain(text, "hello");
        char what[64];
        snprintf(what, sizeof(what), "strcmp align[%u]", shift);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        memset(buffer, 0, sizeof(buffer));
    }
    return bad;
}

// ----------------------------------------------------------- STL и CRT

int LowerBoundCase() {
    using Fn = unsigned*(unsigned*, unsigned*, const unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0063ff30);

    static unsigned kSorted[] = {
        1u, 3u, 3u, 5u, 9u, 9u, 9u, 20u, 0x7fffffffu, 0x80000000u,
        0xfffffffeu,
    };
    static const unsigned kWanted[] = {
        0u, 1u, 2u, 3u, 4u, 9u, 10u, 20u, 0x7fffffffu, 0x80000000u,
        0xffffffffu,
    };
    const unsigned count = sizeof(kSorted) / sizeof(kSorted[0]);

    int bad = 0;
    for (unsigned length = 0; length <= count; ++length) {
        for (unsigned w = 0; w < sizeof(kWanted) / sizeof(kWanted[0]); ++w) {
            unsigned* const ours = nfs::stl::UnsignedWordLowerBound(
                kSorted, kSorted + length, &kWanted[w]);
            unsigned* const theirs =
                original(kSorted, kSorted + length, &kWanted[w]);
            const unsigned a = static_cast<unsigned>(ours - kSorted);
            const unsigned b = static_cast<unsigned>(theirs - kSorted);
            char what[64];
            snprintf(what, sizeof(what), "lowerbound[%u,%u]", length, w);
            bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
        }
    }
    return bad;
}

int FillCase() {
    using Fn = void*(void*, int, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007d4aa0);

    static const unsigned kCounts[] = {0u, 1u, 2u, 3u, 4u, 5u, 7u, 8u,
                                       16u, 17u, 31u, 32u, 33u, 64u};
    static const int kValues[] = {0, 1, 0x5a, 0xff, -1, 0x100};

    int bad = 0;
    for (unsigned shift = 0; shift < 4u; ++shift) {
        for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
            for (unsigned v = 0; v < sizeof(kValues) / sizeof(kValues[0]);
                 ++v) {
                unsigned char ours[96], theirs[96];
                memset(ours, 0xa5, sizeof(ours));
                memset(theirs, 0xa5, sizeof(theirs));
                void* const ra = nfs::memory::Fill(ours + shift,
                                                        kValues[v],
                                                        kCounts[c]);
                void* const rb =
                    original(theirs + shift, kValues[v], kCounts[c]);
                char what[64];
                snprintf(what, sizeof(what), "fill[%u,%u,%u]", shift, c, v);
                bad += nfs::diff::CompareWords(what, ours, theirs,
                                               sizeof(ours));
                const unsigned oa = static_cast<unsigned>(
                    static_cast<unsigned char*>(ra) - ours);
                const unsigned ob = static_cast<unsigned>(
                    static_cast<unsigned char*>(rb) - theirs);
                bad += nfs::diff::CompareWords("fill answer", &oa, &ob,
                                               sizeof(oa));
            }
        }
    }
    return bad;
}

// ---------------------------------------------------- объекты и списки

int SplitBytesCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b2d50);

    static const unsigned kValues[] = {
        0u, 1u, 0xffu, 0x100u, 0x12345678u, 0xffffffffu, 0x80000000u,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kValues) / sizeof(kValues[0]); ++i) {
        unsigned char ours[0x20], theirs[0x20];
        memset(ours, 0x5a, sizeof(ours));
        memset(theirs, 0x5a, sizeof(theirs));
        nfs::frontend::SplitBytes_5b2d50(ours, kValues[i]);
        original(theirs, kValues[i]);
        char what[64];
        snprintf(what, sizeof(what), "splitbytes[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

int ConstructCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00588100);

    int bad = 0;
    for (unsigned i = 0; i < 4u; ++i) {
        unsigned char ours[0x20], theirs[0x20];
        memset(ours, 0x5a, sizeof(ours));
        memset(theirs, 0x5a, sizeof(theirs));
        nfs::frontend::Construct_588100(ours, 0x11110000u + i);
        original(theirs, 0x11110000u + i);
        char what[64];
        snprintf(what, sizeof(what), "construct588100[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// Список: голова — слово по нулевому смещению объекта, узлы несут
// следующего по +0x0 и предыдущего по +0x4. Один прогон строит список
// вставками и разбирает его снятиями, у обеих сторон на своей памяти.
int ListCase() {
    using PushFn = void* NFS_THISCALL(void*, void*);
    using UnlinkFn = void NFS_THISCALL(void*, void*);
    PushFn* const push = nfs::OriginalAt<PushFn>(0x0081962e);
    UnlinkFn* const unlink = nfs::OriginalAt<UnlinkFn>(0x00819648);

    const unsigned kNodes = 5;
    int bad = 0;

    unsigned ours_head = 0, theirs_head = 0;
    unsigned ours_nodes[kNodes][2], theirs_nodes[kNodes][2];
    // Нулями, не мусором: snapshot переводит слова в смещения от базы, а
    // база у двух сторон своя — нетронутое поле обязано быть нулём у обеих.
    memset(ours_nodes, 0, sizeof(ours_nodes));
    memset(theirs_nodes, 0, sizeof(theirs_nodes));

    // Смещения вместо адресов: у двух сторон память разная.
    auto snapshot = [](unsigned head, unsigned nodes[][2], unsigned base,
                       unsigned* out) {
        out[0] = head == 0u ? 0xffffffffu : (head - base) / 8u;
        for (unsigned i = 0; i < kNodes; ++i) {
            for (unsigned f = 0; f < 2u; ++f) {
                const unsigned word = nodes[i][f];
                out[1 + i * 2 + f] =
                    word == 0u ? 0xffffffffu : (word - base) / 8u;
            }
        }
    };

    for (unsigned i = 0; i < kNodes; ++i) {
        nfs::audio::PushFront_81962e(&ours_head, ours_nodes[i]);
        push(&theirs_head, theirs_nodes[i]);
        unsigned a[1 + kNodes * 2], b[1 + kNodes * 2];
        snapshot(ours_head, ours_nodes,
                 reinterpret_cast<unsigned>(ours_nodes), a);
        snapshot(theirs_head, theirs_nodes,
                 reinterpret_cast<unsigned>(theirs_nodes), b);
        char what[64];
        snprintf(what, sizeof(what), "push[%u]", i);
        bad += nfs::diff::CompareWords(what, a, b, sizeof(a));
    }

    // Снимаем в порядке 2, 0 (голова), 4 (хвост), 1, 3.
    static const unsigned kOrder[] = {2u, 0u, 4u, 1u, 3u};
    for (unsigned k = 0; k < kNodes; ++k) {
        const unsigned i = kOrder[k];
        nfs::audio::Unlink_819648(&ours_head, ours_nodes[i]);
        unlink(&theirs_head, theirs_nodes[i]);
        unsigned a[1 + kNodes * 2], b[1 + kNodes * 2];
        snapshot(ours_head, ours_nodes,
                 reinterpret_cast<unsigned>(ours_nodes), a);
        snapshot(theirs_head, theirs_nodes,
                 reinterpret_cast<unsigned>(theirs_nodes), b);
        char what[64];
        snprintf(what, sizeof(what), "unlink[%u]", i);
        bad += nfs::diff::CompareWords(what, a, b, sizeof(a));
    }
    return bad;
}

// Кольцо: счётчик по +0x0, курсор по +0x8, ёмкость по +0xC, записи по
// двенадцать байт с +0x10.
int RingCase() {
    using AdvanceFn = void NFS_THISCALL(void*);
    using CurrentFn = void** NFS_THISCALL(void*, void**);
    AdvanceFn* const advance = nfs::OriginalAt<AdvanceFn>(0x00633d90);
    CurrentFn* const current = nfs::OriginalAt<CurrentFn>(0x00633dc0);

    // (счётчик, курсор, ёмкость)
    static const int kStates[][3] = {
        {0, 0, 4},  {1, 0, 4},  {4, 0, 4},  {4, 3, 4},
        {2, 3, 4},  {-1, 0, 4}, {3, 2, 3},  {1, 0, 1},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kStates) / sizeof(kStates[0]); ++i) {
        unsigned char ours[0x50], theirs[0x50];
        memset(ours, 0x5a, sizeof(ours));
        memset(theirs, 0x5a, sizeof(theirs));
        for (unsigned s = 0; s < 3u; ++s) {
            static const unsigned kOffsets[] = {0u, 8u, 0xcu};
            memcpy(ours + kOffsets[s], &kStates[i][s], 4);
            memcpy(theirs + kOffsets[s], &kStates[i][s], 4);
        }

        void* ours_out = nullptr;
        void* theirs_out = nullptr;
        nfs::message::Current_633dc0(ours, &ours_out);
        current(theirs, &theirs_out);
        const unsigned oa =
            ours_out == nullptr
                ? 0xffffffffu
                : static_cast<unsigned>(static_cast<char*>(ours_out) -
                                        reinterpret_cast<char*>(ours));
        const unsigned ob =
            theirs_out == nullptr
                ? 0xffffffffu
                : static_cast<unsigned>(static_cast<char*>(theirs_out) -
                                        reinterpret_cast<char*>(theirs));
        char what[64];
        snprintf(what, sizeof(what), "ring current[%u]", i);
        bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));

        nfs::message::Advance_633d90(ours);
        advance(theirs);
        snprintf(what, sizeof(what), "ring advance[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// Кольцевой список узлов по +0x8; флаг — бит 4 слова +0x18 каждого узла.
int FlagWalkCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const raise = nfs::OriginalAt<Fn>(0x00503c30);
    Fn* const clear = nfs::OriginalAt<Fn>(0x00503c50);

    struct Node {
        unsigned next;
        unsigned pad[5];
        unsigned flags;
    };

    int bad = 0;
    for (unsigned length = 0; length < 4u; ++length) {
        unsigned char ours[0x40], theirs[0x40];
        Node ours_nodes[4], theirs_nodes[4];
        memset(ours, 0x00, sizeof(ours));
        memset(theirs, 0x00, sizeof(theirs));
        memset(ours_nodes, 0x00, sizeof(ours_nodes));
        memset(theirs_nodes, 0x00, sizeof(theirs_nodes));

        // Голова — сам объект по +0x8; пустое кольцо указывает на себя.
        const unsigned ours_head = reinterpret_cast<unsigned>(ours) + 8u;
        const unsigned theirs_head = reinterpret_cast<unsigned>(theirs) + 8u;
        unsigned* ours_link = reinterpret_cast<unsigned*>(ours + 8);
        unsigned* theirs_link = reinterpret_cast<unsigned*>(theirs + 8);
        for (unsigned i = 0; i < length; ++i) {
            *ours_link = reinterpret_cast<unsigned>(&ours_nodes[i]);
            *theirs_link = reinterpret_cast<unsigned>(&theirs_nodes[i]);
            ours_link = &ours_nodes[i].next;
            theirs_link = &theirs_nodes[i].next;
        }
        *ours_link = ours_head;
        *theirs_link = theirs_head;

        nfs::render::RaiseFlags_503c30(ours);
        raise(theirs);
        unsigned a[5], b[5];
        a[0] = *reinterpret_cast<unsigned*>(ours + 0x18);
        b[0] = *reinterpret_cast<unsigned*>(theirs + 0x18);
        for (unsigned i = 0; i < 4u; ++i) {
            a[1 + i] = ours_nodes[i].flags;
            b[1 + i] = theirs_nodes[i].flags;
        }
        char what[64];
        snprintf(what, sizeof(what), "raiseflags[%u]", length);
        bad += nfs::diff::CompareWords(what, a, b, sizeof(a));

        nfs::render::ClearFlags_503c50(ours);
        clear(theirs);
        a[0] = *reinterpret_cast<unsigned*>(ours + 0x18);
        b[0] = *reinterpret_cast<unsigned*>(theirs + 0x18);
        for (unsigned i = 0; i < 4u; ++i) {
            a[1 + i] = ours_nodes[i].flags;
            b[1 + i] = theirs_nodes[i].flags;
        }
        snprintf(what, sizeof(what), "clearflags[%u]", length);
        bad += nfs::diff::CompareWords(what, a, b, sizeof(a));
    }
    return bad;
}

int NextValueCase() {
    using Fn = unsigned NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00627320);

    // (+0x0, +0x4, +0x8, +0xC)
    static const unsigned kStates[][4] = {
        {0u, 0u, 0u, 0u},
        {1u, 0u, 1u, 0u},
        {0x1234u, 0u, 0x41c64e6du, 0u},
        {0xffffu, 0u, 0xffffffffu, 0x7fffffffu},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kStates) / sizeof(kStates[0]); ++i) {
        unsigned ours[8], theirs[8];
        memset(ours, 0x5a, sizeof(ours));
        memset(theirs, 0x5a, sizeof(theirs));
        memcpy(ours, kStates[i], sizeof(kStates[i]));
        memcpy(theirs, kStates[i], sizeof(kStates[i]));
        for (unsigned step = 0; step < 4u; ++step) {
            const unsigned a = nfs::ai::NextValue_627320(ours);
            const unsigned b = original(theirs);
            char what[64];
            snprintf(what, sizeof(what), "nextvalue[%u,%u]", i, step);
            bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
            bad += nfs::diff::CompareWords("nextvalue state", ours, theirs,
                                           sizeof(ours));
        }
    }
    return bad;
}

int FindKeyCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048eb40);

    // Счётчик по +0x0, записи по восемь байт с +0x4, ключ — первое слово
    // записи, шестнадцать бит, сравнение беззнаковое.
    unsigned char table[4 + 8 * 8];
    memset(table, 0x5a, sizeof(table));
    static const unsigned short kKeys[] = {1u, 5u, 9u, 0x100u, 0x7fffu,
                                           0x8000u, 0xfffeu, 0xffffu};
    const unsigned count = sizeof(kKeys) / sizeof(kKeys[0]);
    memcpy(table, &count, 4);
    for (unsigned i = 0; i < count; ++i) {
        memcpy(table + 4 + i * 8, &kKeys[i], 2);
    }

    static const unsigned kWanted[] = {
        0u, 1u, 2u, 5u, 9u, 0x100u, 0x7fffu, 0x8000u, 0xfffeu, 0xffffu,
        0x10001u,
    };

    int bad = 0;
    for (unsigned w = 0; w < sizeof(kWanted) / sizeof(kWanted[0]); ++w) {
        void* const ours = nfs::audio::FindKey_48eb40(table, kWanted[w]);
        void* const theirs = original(table, kWanted[w]);
        const unsigned a =
            ours == nullptr
                ? 0xffffffffu
                : static_cast<unsigned>(static_cast<char*>(ours) -
                                        reinterpret_cast<char*>(table));
        const unsigned b =
            theirs == nullptr
                ? 0xffffffffu
                : static_cast<unsigned>(static_cast<char*>(theirs) -
                                        reinterpret_cast<char*>(table));
        char what[64];
        snprintf(what, sizeof(what), "findkey[%u]", w);
        bad += nfs::diff::CompareWords(what, &a, &b, sizeof(a));
    }
    // Пустая таблица.
    const unsigned empty = 0;
    memcpy(table, &empty, 4);
    void* const ours_empty = nfs::audio::FindKey_48eb40(table, 1u);
    void* const theirs_empty = original(table, 1u);
    const unsigned ea = ours_empty == nullptr ? 0u : 1u;
    const unsigned eb = theirs_empty == nullptr ? 0u : 1u;
    bad += nfs::diff::CompareWords("findkey empty", &ea, &eb, sizeof(ea));
    return bad;
}

int PlainAccessorCase() {
    using Field18Fn = unsigned(const void*);
    using SelectedFn = unsigned(const void*);
    using Store3Fn = void*(void*, unsigned, unsigned, unsigned);
    using Store4Fn = unsigned(void*, unsigned, unsigned, unsigned, unsigned);
    using ClearFn = unsigned NFS_THISCALL(void*);
    using SlotFn = void* NFS_THISCALL(void*);
    using BlockFn = void* NFS_THISCALL(void*, unsigned*);
    using RecordFn = void* NFS_THISCALL(void*, int);
    Field18Fn* const field18 = nfs::OriginalAt<Field18Fn>(0x0083e390);
    SelectedFn* const selected = nfs::OriginalAt<SelectedFn>(0x00835b40);
    Store3Fn* const store3 = nfs::OriginalAt<Store3Fn>(0x0083e3e0);
    Store4Fn* const store4 = nfs::OriginalAt<Store4Fn>(0x0084b560);
    ClearFn* const clear = nfs::OriginalAt<ClearFn>(0x004ff180);
    SlotFn* const slot = nfs::OriginalAt<SlotFn>(0x0078bbe0);
    BlockFn* const block = nfs::OriginalAt<BlockFn>(0x004b1d60);
    RecordFn* const record = nfs::OriginalAt<RecordFn>(0x0056ecf0);

    int bad = 0;
    unsigned char object[0x100];
    for (unsigned pass = 0; pass < 3u; ++pass) {
        memset(object, static_cast<int>(0x5a + pass), sizeof(object));
        const unsigned index = pass;
        memcpy(object + 0x58, &index, 4);
        const int counter = pass == 0 ? 0 : (pass == 1 ? 1 : -1);
        memcpy(object + 0x18, &counter, 4);

        const unsigned a18 = nfs::net::Field18_83e390(object);
        const unsigned b18 = field18(object);
        bad += nfs::diff::CompareWords("field18", &a18, &b18, sizeof(a18));

        const unsigned asel = nfs::net::SelectedWord_835b40(object);
        const unsigned bsel = selected(object);
        bad += nfs::diff::CompareWords("selected", &asel, &bsel, sizeof(asel));

        unsigned char ours[0x100], theirs[0x100];
        memcpy(ours, object, sizeof(ours));
        memcpy(theirs, object, sizeof(theirs));
        nfs::net::Store3_83e3e0(ours, 0x1111u, 0x2222u, 0x3333u);
        store3(theirs, 0x1111u, 0x2222u, 0x3333u);
        bad += nfs::diff::CompareWords("store3", ours, theirs, sizeof(ours));

        memcpy(ours, object, sizeof(ours));
        memcpy(theirs, object, sizeof(theirs));
        const unsigned r4a =
            nfs::net::Store4_84b560(ours, 1u, 2u, 3u, 4u);
        const unsigned r4b = store4(theirs, 1u, 2u, 3u, 4u);
        bad += nfs::diff::CompareWords("store4", ours, theirs, sizeof(ours));
        bad += nfs::diff::CompareWords("store4 answer", &r4a, &r4b,
                                       sizeof(r4a));

        memcpy(ours, object, sizeof(ours));
        memcpy(theirs, object, sizeof(theirs));
        nfs::render::ClearPair_4ff180(ours);
        clear(theirs);
        bad += nfs::diff::CompareWords("clearpair", ours, theirs,
                                       sizeof(ours));

        // Слот по +0x8: занятый и пустой.
        memcpy(ours, object, sizeof(ours));
        memcpy(theirs, object, sizeof(theirs));
        const unsigned empty = 0xffffffffu;
        if (pass == 1u) {
            memcpy(ours + 8, &empty, 4);
            memcpy(theirs + 8, &empty, 4);
        }
        void* const sa = nfs::frontend::SlotAt8_78bbe0(ours);
        void* const sb = slot(theirs);
        const unsigned soa =
            sa == nullptr ? 0xffffffffu
                          : static_cast<unsigned>(static_cast<char*>(sa) -
                                                  reinterpret_cast<char*>(ours));
        const unsigned sob =
            sb == nullptr
                ? 0xffffffffu
                : static_cast<unsigned>(static_cast<char*>(sb) -
                                        reinterpret_cast<char*>(theirs));
        bad += nfs::diff::CompareWords("slot8", &soa, &sob, sizeof(soa));

        unsigned ours_size = 0, theirs_size = 0;
        void* const ba = nfs::audio::BlockAt40_4b1d60(ours, &ours_size);
        void* const bb = block(theirs, &theirs_size);
        const unsigned boa = static_cast<unsigned>(
            static_cast<char*>(ba) - reinterpret_cast<char*>(ours));
        const unsigned bob = static_cast<unsigned>(
            static_cast<char*>(bb) - reinterpret_cast<char*>(theirs));
        bad += nfs::diff::CompareWords("block40", &boa, &bob, sizeof(boa));
        bad += nfs::diff::CompareWords("block40 size", &ours_size,
                                       &theirs_size, sizeof(ours_size));
        nfs::audio::BlockAt40_4b1d60(ours, nullptr);
        block(theirs, nullptr);
    }

    static const int kIndexes[] = {-1, 0, 1, 199, 200, 201, 1000};
    unsigned char base[0x20];
    for (unsigned i = 0; i < sizeof(kIndexes) / sizeof(kIndexes[0]); ++i) {
        void* const ra = nfs::frontend::RecordAt_56ecf0(base, kIndexes[i]);
        void* const rb = record(base, kIndexes[i]);
        const unsigned oa =
            ra == nullptr ? 0xffffffffu
                          : static_cast<unsigned>(static_cast<char*>(ra) -
                                                  reinterpret_cast<char*>(base));
        const unsigned ob =
            rb == nullptr ? 0xffffffffu
                          : static_cast<unsigned>(static_cast<char*>(rb) -
                                                  reinterpret_cast<char*>(base));
        char what[64];
        snprintf(what, sizeof(what), "record56ecf0[%d]", kIndexes[i]);
        bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00444dc0, "CrossProduct_444dc0", CrossProductCase);
NFS_DIFF_CASE(0x00410180, "LengthOf_410180", LengthCase);
NFS_DIFF_CASE(0x00401d70, "Clamp_401d70", ClampCase);
NFS_DIFF_CASE(0x0045d9e0, "RandomScaledFrom_45d9e0", RandomScaledFromCase);
NFS_DIFF_CASE(0x00572ff0, "IndexOfBit/BitOfIndex/TokenFor", BitsCase);
NFS_DIFF_CASE(0x0083ad80, "MaskOfName_83ad80", MaskOfNameCase);
NFS_DIFF_CASE(0x0083af60, "PackVersion_83af60", PackVersionCase);
NFS_DIFF_CASE(0x005b37c0, "WideCopy_5b37c0", WideCopyCase);
NFS_DIFF_CASE(0x00846110, "CompareNoCase/Compare", CompareCase);
NFS_DIFF_CASE(0x0063ff30, "UnsignedWordLowerBound", LowerBoundCase);
NFS_DIFF_CASE(0x007d4aa0, "Fill_7d4aa0", FillCase);
NFS_DIFF_CASE(0x005b2d50, "SplitBytes_5b2d50", SplitBytesCase);
NFS_DIFF_CASE(0x00588100, "Construct_588100", ConstructCase);
NFS_DIFF_CASE(0x0081962e, "PushFront/Unlink", ListCase);
NFS_DIFF_CASE(0x00633d90, "Advance/Current", RingCase);
NFS_DIFF_CASE(0x00503c30, "RaiseFlags/ClearFlags", FlagWalkCase);
NFS_DIFF_CASE(0x00627320, "NextValue_627320", NextValueCase);
NFS_DIFF_CASE(0x0048eb40, "FindKey_48eb40", FindKeyCase);
NFS_DIFF_CASE(0x0083e390, "плоские аксессоры", PlainAccessorCase);
