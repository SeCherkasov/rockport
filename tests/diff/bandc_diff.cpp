#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"

// Разборы полосы C: два тела, которым не нужно ни игровое состояние, ни
// импорты, — декодер шестнадцатеричных пар и перенос блока байт.

namespace nfs::attrib {
void NFS_REGPARM3 HexToBytes_4529d0(const char* text, unsigned unused_edx,
                                    unsigned char* out);
}  // namespace nfs::attrib

namespace nfs::ai {
float NFS_THISCALL SaturatedRatio_409c40(void* self, float divisor);
void* PickRoadblockSetup(float distance, int capacity, unsigned which);
void ClosestOffsetBetweenSegments_409f90(float* out, const float* firstStart,
                                         const float* firstEnd,
                                         const float* secondStart,
                                         const float* secondEnd);
}  // namespace nfs::ai

namespace nfs::math {
bool CrossSegmentWithPlane_4875b0(const float* start);
}  // namespace nfs::math

namespace nfs::audio {
void NFS_THISCALL MirrorRecordsThroughLinks_49e7a0(void* self, void* source,
                                                   void* target,
                                                   unsigned char keepFirst,
                                                   const unsigned* mask);
}  // namespace nfs::audio

namespace {

// ------------------------------------------------------------ hex

int HexToBytesCase() {
    using Fn = void NFS_REGPARM3(const char*, unsigned, unsigned char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004529d0);

    // Обычные пары, обе буквенные записи, нечётный хвост, пустая строка,
    // мусор вне всех трёх диапазонов и байт со старшим битом: у оригинала
    // сравнение знаковое, поэтому 0x80 и выше проходят мимо всех проверок.
    static const char kHigh[] = {'f', static_cast<char>(0x80),
                                 static_cast<char>(0xff), '0', 0};
    static const char* const kTexts[] = {
        "",     "0",        "00",       "ff",   "FF",     "fF",
        "0123456789abcdef", "0123456789ABCDEF", "a",      "abc",
        "zz",   "  ",       "/:@G`g",   "\x7f\x7f",       kHigh,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kTexts) / sizeof(kTexts[0]); ++i) {
        unsigned char ours[32];
        unsigned char theirs[32];
        memset(ours, 0xa5, sizeof(ours));
        memset(theirs, 0xa5, sizeof(theirs));

        nfs::attrib::HexToBytes_4529d0(kTexts[i], 0, ours);
        original(kTexts[i], 0, theirs);

        char what[64];
        snprintf(what, sizeof(what), "hex[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------------ перенос блока

int MoveOverlappingCase() {
    using Fn = void(void*, const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045ed50);

    // Тройки (смещение источника, смещение приёмника, длина) в общем буфере.
    // Существенны здесь три случая, на которые оригинал делится: приёмник
    // ниже источника, приёмник выше и блоки не задевают друг друга, приёмник
    // выше и задевают — последний идёт кусками по величине зазора, и длина,
    // не кратная зазору, проверяет остаток.
    static const unsigned kMoves[][3] = {
        {0, 40, 16},  // не пересекаются
        {8, 0, 24},   // приёмник ниже — прямой проход
        {0, 8, 24},   // приёмник выше, зазор 8 меньше длины
        {0, 4, 30},   // зазор 4, длина не кратна ему
        {0, 1, 17},   // зазор в один байт: кусков много, остаток один
        {4, 4, 12},   // сам в себя
        {0, 40, 0},   // ноль
        {0, 40, 1},   // один байт
        {0, 3, 3},    // зазор ровно равен длине
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kMoves) / sizeof(kMoves[0]); ++i) {
        unsigned char ours[80];
        unsigned char theirs[80];
        for (unsigned j = 0; j < sizeof(ours); ++j) {
            ours[j] = static_cast<unsigned char>(j + 1);
            theirs[j] = static_cast<unsigned char>(j + 1);
        }

        nfs::memory::MoveBytes(ours + kMoves[i][1],
                               ours + kMoves[i][0], kMoves[i][2]);
        original(theirs + kMoves[i][1], theirs + kMoves[i][0], kMoves[i][2]);

        char what[64];
        snprintf(what, sizeof(what), "move[%u]", i);
        bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
    }
    return bad;
}

// ------------------------------------------------------------ насыщенное частное

int SaturatedRatioCase() {
    using Fn = float NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00409c40);

    // Делитель: ноль, обе стороны порога 1e-9, обычные величины, и такие,
    // на которых частное выходит за оба зажима. Особые значения проверяют
    // ветвление, неудобные десятичные доли -- округление посреди выражения:
    // сторож у оригинала смотрит на широкое частное, а отвечает он узким.
    static const float kDivisors[] = {
        0.0f,      -0.0f,     1e-10f,    -1e-10f,   1e-9f,     -1e-9f,
        2e-9f,     1.0f,      -1.0f,     0.5f,      -0.5f,     3.0f,
        0.1f,      0.3f,      0.7f,      -0.35f,    1e-4f,     -1e-4f,
        1e30f,     1e-30f,    0.0009f,   1000.0f,
    };
    static const float kFields[] = {
        0.0f,     -0.0f,    0.0005f,  -0.0005f, 0.001f,   -0.001f,
        0.002f,   1.0f,     -1.0f,    0.1f,     0.7f,     -0.35f,
        999.0f,   1000.0f,  1001.0f,  -1000.0f, -1001.0f, 1e6f,
        -1e6f,    1e-30f,
    };

    int bad = 0;
    for (unsigned f = 0; f < sizeof(kFields) / sizeof(kFields[0]); ++f) {
        // Единственное поле, которого функция касается, -- +0x80; всё
        // остальное залито узнаваемым мусором, чтобы промах смещения был
        // виден расхождением, а не совпал случайно с нулём.
        unsigned char object[0x90];
        memset(object, 0xa5, sizeof(object));
        memcpy(object + 0x80, &kFields[f], sizeof(float));

        for (unsigned d = 0; d < sizeof(kDivisors) / sizeof(kDivisors[0]);
             ++d) {
            const float ours =
                nfs::ai::SaturatedRatio_409c40(object, kDivisors[d]);
            const float theirs = original(object, kDivisors[d]);

            char what[64];
            snprintf(what, sizeof(what), "ratio[%u][%u]", f, d);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    return bad;
}

// ------------------------------------------------------------ выбор записи

int PickTableRecordCase() {
    using Fn = void*(float, int, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004063d0);

    // Обе таблицы лежат в образе заполненными: расстояния от 5.5 до 15,
    // счётчики от 1 до 4. Поэтому проверяются оба выбора таблицы, оба конца
    // диапазона расстояний, точные совпадения с записями (там разность ровно
    // ноль -- ветвь «не строго больше») и неудобные доли между ними, на
    // которых слышно округление разности.
    static const float kDistances[] = {
        0.0f,   -1.0f,  0.05f,  0.1f,   1.0f,   5.4f,   5.5f,   5.5001f,
        6.5f,   7.0f,   8.0f,   8.5f,   9.3f,   12.0f,  13.7f,  14.1f,
        15.0f,  15.7f,  100.0f, 1e30f,
    };
    static const int kCapacities[] = {0, 1, 2, 3, 4, 5, -1, 100};
    static const unsigned kTables[] = {0u, 1u, 2u, 0x100u, 0xffu};

    int bad = 0;
    for (unsigned t = 0; t < sizeof(kTables) / sizeof(kTables[0]); ++t) {
        for (unsigned c = 0; c < sizeof(kCapacities) / sizeof(kCapacities[0]);
             ++c) {
            for (unsigned d = 0;
                 d < sizeof(kDistances) / sizeof(kDistances[0]); ++d) {
                void* const ours = nfs::ai::PickRoadblockSetup(
                    kDistances[d], kCapacities[c], kTables[t]);
                void* const theirs =
                    original(kDistances[d], kCapacities[c], kTables[t]);

                char what[64];
                snprintf(what, sizeof(what), "pick[%u][%u][%u]", t, c, d);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof ours);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------------ отрезок и плоскость

// Оригинал берёт четыре аргумента в регистрах и один на стеке, так что позвать
// его обычным указателем на функцию нельзя. Переходник кладёт их по местам:
// eax -- точка плоскости, esi -- конец отрезка, edi -- нормаль, edx -- приёмник,
// а начало отрезка уходит на стек. Соглашение cdecl, поэтому стек снимает он.
bool __attribute__((naked))
CallCrossOriginal(const float* /*point*/, const float* /*end*/,
                  const float* /*normal*/, float* /*out*/,
                  const float* /*start*/) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov 0x0c(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%esi\n\t"
                     "mov 0x14(%%esp), %%edi\n\t"
                     "mov 0x18(%%esp), %%edx\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "mov %0, %%ecx\n\t"
                     "call *%%ecx\n\t"
                     "add $0x4, %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret" :: "i"(0x004875b0));
    __builtin_unreachable();
}

// То же для нашей подмены: переходник у неё свой, но звать её надо теми же
// регистрами, а не по подписи, которую видит компилятор.
bool __attribute__((naked))
CallCrossOurs(const float* /*point*/, const float* /*end*/,
              const float* /*normal*/, float* /*out*/,
              const float* /*start*/) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov 0x0c(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%esi\n\t"
                     "mov 0x14(%%esp), %%edi\n\t"
                     "mov 0x18(%%esp), %%edx\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "mov %0, %%ecx\n\t"
                     "call *%%ecx\n\t"
                     "add $0x4, %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret"
                     :: "i"(&nfs::math::CrossSegmentWithPlane_4875b0));
    __builtin_unreachable();
}

int CrossSegmentWithPlaneCase() {
    const float nan = __builtin_nanf("");
    const float inf = __builtin_inff();

    // Точные двоичные значения проверяют ветвление; округление посреди
    // выражения слышно только на десятичных долях, поэтому здесь и те, и
    // другие. Нормаль почти перпендикулярная отрезку даёт знаменатель у самого
    // порога 1e-6, ради которого стои́т первая проверка.
    const float kVectors[][3] = {
        {0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        {1.0f, 1.0f, 1.0f},
        {-1.0f, 2.0f, -3.0f},
        {0.1f, 0.3f, 0.7f},
        {0.35f, -0.35f, 0.05f},
        {1e-7f, 2e-7f, -3e-7f},
        {1e7f, -1e7f, 3.5f},
        {-0.0f, 0.5f, 2.0f},
        {nan, 1.0f, 2.0f},
        {0.0f, inf, 1.0f},
        {0.9f, 0.9f, 0.9f},
    };
    const unsigned kCount = sizeof(kVectors) / sizeof(kVectors[0]);

    int bad = 0;
    for (unsigned p = 0; p < kCount; ++p) {
        for (unsigned e = 0; e < kCount; ++e) {
            for (unsigned n = 0; n < kCount; ++n) {
                for (unsigned s = 0; s < 5; ++s) {
                    float ours[3];
                    float theirs[3];
                    memset(ours, 0xa5, sizeof(ours));
                    memset(theirs, 0xa5, sizeof(theirs));

                    const bool oursAnswer = CallCrossOurs(
                        kVectors[p], kVectors[e], kVectors[n], ours,
                        kVectors[s]);
                    const bool theirsAnswer = CallCrossOriginal(
                        kVectors[p], kVectors[e], kVectors[n], theirs,
                        kVectors[s]);

                    char what[80];
                    snprintf(what, sizeof(what), "cross[%u][%u][%u][%u]", p, e,
                             n, s);
                    const unsigned char oursTag = oursAnswer ? 1u : 0u;
                    const unsigned char theirsTag = theirsAnswer ? 1u : 0u;
                    bad += nfs::diff::CompareWords(what, &oursTag, &theirsTag,
                                                   sizeof oursTag);
                    bad += nfs::diff::CompareFloats(what, ours, theirs, 3);
                }
            }
        }
    }

    // Приёмник поверх начала отрезка и поверх его конца: оригинал кладёт
    // направление в приёмник и перечитывает его для масштаба, поэтому порядок
    // записей виден только при наложении.
    for (unsigned p = 0; p < kCount; ++p) {
        for (unsigned e = 0; e < kCount; ++e) {
            for (unsigned which = 0; which < 2; ++which) {
                float oursEnd[3];
                float oursStart[3];
                float theirsEnd[3];
                float theirsStart[3];
                memcpy(oursEnd, kVectors[e], sizeof oursEnd);
                memcpy(theirsEnd, kVectors[e], sizeof theirsEnd);
                memcpy(oursStart, kVectors[1], sizeof oursStart);
                memcpy(theirsStart, kVectors[1], sizeof theirsStart);

                float* const oursOut = which == 0 ? oursStart : oursEnd;
                float* const theirsOut = which == 0 ? theirsStart : theirsEnd;

                const bool oursAnswer = CallCrossOurs(
                    kVectors[p], oursEnd, kVectors[4], oursOut, oursStart);
                const bool theirsAnswer = CallCrossOriginal(
                    kVectors[p], theirsEnd, kVectors[4], theirsOut,
                    theirsStart);

                char what[80];
                snprintf(what, sizeof(what), "crossalias[%u][%u][%u]", p, e,
                         which);
                const unsigned char oursTag = oursAnswer ? 1u : 0u;
                const unsigned char theirsTag = theirsAnswer ? 1u : 0u;
                bad += nfs::diff::CompareWords(what, &oursTag, &theirsTag,
                                               sizeof oursTag);
                bad += nfs::diff::CompareFloats(what, oursEnd, theirsEnd, 3);
                bad += nfs::diff::CompareFloats(what, oursStart, theirsStart, 3);
            }
        }
    }
    return bad;
}

// ------------------------------------------------- два отрезка

int ClosestOffsetCase() {
    using Fn = void(float*, const float*, const float*, const float*,
                    const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00409f90);

    const float nan = __builtin_nanf("");
    const float inf = __builtin_inff();

    // Точки подобраны так, чтобы через каскад прошли все его ветви: пары
    // параллельных отрезков (определитель у самого порога 1e-20), вырожденный
    // отрезок нулевой длины (a = 0, зажим по -d), пересекающиеся и скрещенные,
    // и десятичные доли -- на точных двоичных значениях округление посреди
    // выражения не слышно.
    const float kPoints[][3] = {
        {0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        {1.0f, 1.0f, 1.0f},
        {-2.0f, 0.5f, 3.0f},
        {0.1f, 0.3f, 0.7f},
        {0.35f, -0.35f, 0.05f},
        {1e-11f, 2e-11f, -3e-11f},
        {1e6f, -1e6f, 3.5f},
        {0.9f, 0.9f, 0.9f},
        {nan, 1.0f, 2.0f},
        {0.0f, inf, 1.0f},
    };
    const unsigned kCount = sizeof(kPoints) / sizeof(kPoints[0]);

    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        for (unsigned b = 0; b < kCount; ++b) {
            for (unsigned c = 0; c < kCount; ++c) {
                for (unsigned d = 0; d < kCount; ++d) {
                    float ours[3];
                    float theirs[3];
                    memset(ours, 0xa5, sizeof(ours));
                    memset(theirs, 0xa5, sizeof(theirs));

                    nfs::ai::ClosestOffsetBetweenSegments_409f90(
                        ours, kPoints[a], kPoints[b], kPoints[c], kPoints[d]);
                    original(theirs, kPoints[a], kPoints[b], kPoints[c],
                             kPoints[d]);

                    char what[80];
                    snprintf(what, sizeof(what), "offset[%u][%u][%u][%u]", a, b,
                             c, d);
                    bad += nfs::diff::CompareFloats(what, ours, theirs, 3);
                }
            }
        }
    }
    return bad;
}


// ------------------------------------------------------------ зеркало записей

// 0x0049E7A0. Владельца стенд сочиняет сам: тело читает у него ровно две вещи
// — число записей по +0x8 и перестановку по +0x3C с шагом 0x70. Остальное
// залито 0xA5, и всякое чтение мимо этих двух мест вылезло бы расхождением.
//
// Перебираются четыре независимых оси: перестановка (тождество, разворот,
// пары, самоотображения, слияние в одну запись, сдвиг), маска (её нет,
// сплошная, две прореженные, пустая), хвостовая правка и совпадение
// источника с приёмником. Совпадение здесь не приправа, а половина функции:
// у оригинала это две разные ветви, обмен на месте против переноса.

int MirrorRecordsCase() {
    using Fn = void NFS_THISCALL(void*, void*, void*, unsigned char,
                                 const unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0049e7a0);

    static const int kMaxCount = 8;
    static const unsigned kRecordWords = 12;   // 0x30 байт
    static const unsigned kOwnerBytes = 0x3cu + kMaxCount * 0x70u;

    // Неудобные значения вперемешку с обычными: округления здесь нет, а вот
    // знак, ноль обоих знаков, бесконечность и оба вида не-числа проходят
    // через fchs и через целочисленную пересылку по-разному.
    static const unsigned kFill[] = {
        0x00000000u, 0x80000000u, 0x3f800000u, 0xbf800000u,
        0x7f800000u, 0xff800000u, 0x7fc00001u, 0x7f800001u,
        0x00000001u, 0x80800000u, 0x41200000u, 0xc1200000u,
        0x3dcccccdu, 0xbdcccccdu, 0x4b7fffffu, 0xdeadbeefu,
    };
    static const unsigned kFillCount = sizeof(kFill) / sizeof(kFill[0]);

    static const int kLinks[][kMaxCount] = {
        {0, 1, 2, 3, 4, 5, 6, 7},
        {7, 6, 5, 4, 3, 2, 1, 0},
        {1, 0, 3, 2, 5, 4, 7, 6},
        {0, 2, 1, 3, 5, 4, 7, 6},
        {0, 0, 0, 0, 0, 0, 0, 0},
        {3, 4, 5, 6, 7, 0, 1, 2},
        {7, 7, 7, 7, 7, 7, 7, 7},
    };
    static const unsigned kLinkSets = sizeof(kLinks) / sizeof(kLinks[0]);

    static const unsigned kMasks[][2] = {
        {0xffffffffu, 0xffffffffu},
        {0x00000015u, 0u},
        {0x0000002au, 0u},
        {0x00000000u, 0u},
        {0x00000021u, 0u},
    };
    static const unsigned kMaskSets = sizeof(kMasks) / sizeof(kMasks[0]);

    int bad = 0;
    // Развёрнутые вчетверо петли и их остатки — разный код, поэтому счёт
    // перебирается целиком: 0 берёт один хвост, 1..3 только остаток, 4 ровно
    // один развёрнутый блок, 5..7 оба.
    for (int count = 0; count <= kMaxCount; ++count) {
    for (unsigned set = 0; set < kLinkSets; ++set) {
        for (unsigned maskIndex = 0; maskIndex <= kMaskSets; ++maskIndex) {
            const unsigned* const mask =
                maskIndex == kMaskSets ? nullptr : kMasks[maskIndex];
            for (unsigned keep = 0; keep < 2; ++keep) {
                for (unsigned inPlace = 0; inPlace < 2; ++inPlace) {
                    unsigned char ownerOurs[kOwnerBytes];
                    unsigned char ownerTheirs[kOwnerBytes];
                    memset(ownerOurs, 0xa5, sizeof(ownerOurs));
                    *reinterpret_cast<int*>(ownerOurs + 8) = count;
                    for (int i = 0; i < kMaxCount; ++i) {
                        int linked = kLinks[set][i];
                        if (count > 0 && linked >= count) {
                            linked = count - 1;
                        }
                        *reinterpret_cast<int*>(ownerOurs + 0x3c + i * 0x70) =
                            linked;
                    }
                    memcpy(ownerTheirs, ownerOurs, sizeof(ownerOurs));

                    unsigned sourceOurs[kMaxCount * kRecordWords];
                    unsigned targetOurs[kMaxCount * kRecordWords];
                    unsigned sourceTheirs[kMaxCount * kRecordWords];
                    unsigned targetTheirs[kMaxCount * kRecordWords];

                    for (unsigned w = 0; w < kMaxCount * kRecordWords; ++w) {
                        sourceOurs[w] = kFill[(w + set * 5u) % kFillCount];
                        targetOurs[w] = kFill[(w * 3u + 7u) % kFillCount];
                    }
                    memcpy(sourceTheirs, sourceOurs, sizeof(sourceOurs));
                    memcpy(targetTheirs, targetOurs, sizeof(targetOurs));

                    void* const sourceSideOurs =
                        inPlace ? targetOurs : sourceOurs;
                    void* const sourceSideTheirs =
                        inPlace ? targetTheirs : sourceTheirs;

                    nfs::audio::MirrorRecordsThroughLinks_49e7a0(
                        ownerOurs, sourceSideOurs, targetOurs,
                        static_cast<unsigned char>(keep), mask);
                    original(ownerTheirs, sourceSideTheirs, targetTheirs,
                             static_cast<unsigned char>(keep), mask);

                    char what[112];
                    snprintf(what, sizeof(what),
                             "mirror[n=%d set=%u mask=%u keep=%u place=%u]"
                             ".target",
                             count, set, maskIndex, keep, inPlace);
                    bad += nfs::diff::CompareWords(what, targetOurs,
                                                   targetTheirs,
                                                   sizeof(targetOurs));
                    snprintf(what, sizeof(what),
                             "mirror[n=%d set=%u mask=%u keep=%u place=%u]"
                             ".source",
                             count, set, maskIndex, keep, inPlace);
                    bad += nfs::diff::CompareWords(what, sourceOurs,
                                                   sourceTheirs,
                                                   sizeof(sourceOurs));
                    snprintf(what, sizeof(what),
                             "mirror[n=%d set=%u mask=%u keep=%u place=%u]"
                             ".owner",
                             count, set, maskIndex, keep, inPlace);
                    bad += nfs::diff::CompareWords(what, ownerOurs, ownerTheirs,
                                                   sizeof(ownerOurs));
                }
            }
        }
    }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0049e7a0, "MirrorRecordsThroughLinks_49e7a0",
              MirrorRecordsCase);
NFS_DIFF_CASE(0x004063d0, "PickRoadblockSetup", PickTableRecordCase);
NFS_DIFF_CASE(0x00409c40, "SaturatedRatio_409c40", SaturatedRatioCase);
NFS_DIFF_CASE(0x004529d0, "HexToBytes_4529d0", HexToBytesCase);
NFS_DIFF_CASE(0x0045ed50, "MoveOverlapping_45ed50", MoveOverlappingCase);
NFS_DIFF_CASE(0x004875b0, "CrossSegmentWithPlane_4875b0",
              CrossSegmentWithPlaneCase);
NFS_DIFF_CASE(0x00409f90, "ClosestOffsetBetweenSegments_409f90",
              ClosestOffsetCase);
