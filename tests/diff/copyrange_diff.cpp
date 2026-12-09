#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/containers/word_range.h"

// Разбор копии диапазона — того самого тела, что лежит по шестидесяти четырём
// адресам сразу. Оно только читает и пишет переданную память, никуда не
// уходит и ничего игрового не трогает, так что стенд проверяет его целиком.
//
// Проверяются три вещи, которые дизассемблер показывает, а глаз пропускает:
// возвращаемый указатель (он продвинут на длину диапазона, и вызывающие
// продолжают заполнение именно с него), перекрытие источника с приёмником в
// обе стороны (оригинал копирует вперёд, поэтому одно направление портит
// источник, а другое нет — и это его собственное поведение) и пустой
// диапазон при нулевом приёмнике.
//
// Чего здесь нет: непустой диапазон при нулевом приёмнике. Оригинал на нём
// пишет по адресу четыре во второй же итерации — падение и есть его ответ,
// стенду такое проверять нечем.

namespace {

using Fn = unsigned*(unsigned*, unsigned*, unsigned*);

int CopyRangeCase() {
    Fn* const original = nfs::OriginalAt<Fn>(0x0045b420);

    static const unsigned kCounts[] = {0u, 1u, 2u, 3u, 7u, 16u, 64u};

    int bad = 0;
    for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
        const unsigned count = kCounts[c];
        unsigned src_a[64], src_b[64], dst_a[64], dst_b[64];
        for (unsigned i = 0; i < 64; ++i) {
            src_a[i] = src_b[i] = 0xa5000000u + i;
        }
        memset(dst_a, 0x5a, sizeof(dst_a));
        memset(dst_b, 0x5a, sizeof(dst_b));

        unsigned* const end_a = nfs::containers::CopyWords(src_a, src_a + count, dst_a);
        unsigned* const end_b = original(src_b, src_b + count, dst_b);

        char what[64];
        snprintf(what, sizeof(what), "copy[%u] data", count);
        bad += nfs::diff::CompareWords(what, dst_a, dst_b, sizeof(dst_a));
        const unsigned off_a = static_cast<unsigned>(end_a - dst_a);
        const unsigned off_b = static_cast<unsigned>(end_b - dst_b);
        snprintf(what, sizeof(what), "copy[%u] end", count);
        bad += nfs::diff::CompareWords(what, &off_a, &off_b, sizeof(off_a));
    }

    // Перекрытие: приёмник впереди источника и позади него. Оба буфера
    // заполняются одинаково, обе стороны работают каждая на своём.
    for (int shift = -3; shift <= 3; ++shift) {
        if (shift == 0) {
            continue;
        }
        unsigned buf_a[32], buf_b[32];
        for (unsigned i = 0; i < 32; ++i) {
            buf_a[i] = buf_b[i] = 0x1000u + i;
        }
        unsigned* const first_a = buf_a + 8;
        unsigned* const first_b = buf_b + 8;
        nfs::containers::CopyWords(first_a, first_a + 12, first_a + shift);
        original(first_b, first_b + 12, first_b + shift);
        char what[64];
        snprintf(what, sizeof(what), "overlap[%d]", shift);
        bad += nfs::diff::CompareWords(what, buf_a, buf_b, sizeof(buf_a));
    }

    // Пустой диапазон при нулевом приёмнике: обе стороны обязаны вернуть ноль,
    // ничего не тронув.
    unsigned* const null_a = nfs::containers::CopyWords(nullptr, nullptr, nullptr);
    unsigned* const null_b = original(nullptr, nullptr, nullptr);
    bad += nfs::diff::CompareWords("copy[null]", &null_a, &null_b, sizeof(null_a));
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045b420, "CopyRange", CopyRangeCase);
