#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разбор выбора ядра субпиксельного предсказания во второй копии декодера
// VP6 — двух братьев 0x00817DB4 и 0x00818638. Оба зовут ядра по адресу,
// ядра и таблицы весов (0x0090B440, 0x0090B540, 0x0090B770, 0x0090B870)
// лежат в образе готовыми, так что стенд сверяет всё тело целиком.
//
// Заведён 26 сентября 2026 после битой картинки в заставках: оригинал
// подаёт ядру МЕНЬШИЙ из двух опорных указателей (он остаётся в edx после
// модуля разности), а наше тело всегда подавало первый. Поэтому каждый
// случай гоняется в обе стороны: `to` выше `from` и ниже него. Проверка
// одного направления этот дефект не видит.

namespace nfs::audio {
void PredictBlock_817db4(const unsigned char* from, const unsigned char* to,
                         void* destination, int pitch, unsigned firstRow,
                         unsigned secondRow, int wide);
void PredictBlock_818638(const unsigned char* from, const unsigned char* to,
                         void* destination, int pitch, unsigned firstRow,
                         unsigned secondRow, int form);
}  // namespace nfs::audio

namespace {

using Fn = void(const unsigned char*, const unsigned char*, void*, int,
                unsigned, unsigned, int);

const int kPitch = 48;

// Кадр с неповторяющимся узором: сдвиг на байт или на строку меняет каждое
// значение блока.
void FillFrame(unsigned char* frame) {
    for (int y = 0; y < kPitch; ++y) {
        for (int x = 0; x < kPitch; ++x) {
            frame[y * kPitch + x] =
                static_cast<unsigned char>(x * 37 + y * 101 + (x ^ y) * 13);
        }
    }
}

int RunCase(const char* name, Fn* ours, Fn* original) {
    // Any other distance picks no kernel, and both sides then widen their
    // own uninitialised scratch block -- the original does the same, so it
    // is not compared here.
    static const int kOffsets[] = {1, kPitch, kPitch - 1, kPitch + 1, 0};
    static const unsigned kRows[][2] = {{0, 0}, {1, 3}, {3, 5}, {5, 7},
                                        {7, 2}};
    alignas(16) static unsigned char frame[kPitch * kPitch];
    FillFrame(frame);
    const unsigned char* const base = frame + 16 * kPitch + 16;

    int bad = 0;
    for (int flag = 0; flag < 2; ++flag) {
        for (unsigned o = 0; o < sizeof(kOffsets) / sizeof(kOffsets[0]);
             ++o) {
            for (int sign = -1; sign <= 1; sign += 2) {
                for (unsigned r = 0; r < sizeof(kRows) / sizeof(kRows[0]);
                     ++r) {
                    alignas(16) unsigned char out_a[0x400];
                    alignas(16) unsigned char out_b[0x400];
                    memset(out_a, 0x5a, sizeof(out_a));
                    memset(out_b, 0x5a, sizeof(out_b));
                    const unsigned char* const to = base + sign * kOffsets[o];
                    ours(base, to, out_a, kPitch, kRows[r][0], kRows[r][1],
                         flag);
                    original(base, to, out_b, kPitch, kRows[r][0],
                             kRows[r][1], flag);
                    // The kernels are MMX and leave without `emms`; the
                    // cases after this one count on a clean x87 stack.
                    __asm__ volatile("emms");
                    char what[96];
                    snprintf(what, sizeof(what), "%s[flag %d, to %+d, rows %u/%u]",
                             name, flag, sign * kOffsets[o], kRows[r][0],
                             kRows[r][1]);
                    bad += nfs::diff::CompareWords(what, out_a, out_b,
                                                   sizeof(out_a));
                }
            }
        }
    }
    return bad;
}

int PredictScratchCase() {
    return RunCase("PredictBlock_817db4", nfs::audio::PredictBlock_817db4,
                   nfs::OriginalAt<Fn>(0x00817db4));
}

int PredictWideCase() {
    return RunCase("PredictBlock_818638", nfs::audio::PredictBlock_818638,
                   nfs::OriginalAt<Fn>(0x00818638));
}

}  // namespace

NFS_DIFF_CASE(0x00817db4, "PredictBlock_817db4", PredictScratchCase);
NFS_DIFF_CASE(0x00818638, "PredictBlock_818638", PredictWideCase);
