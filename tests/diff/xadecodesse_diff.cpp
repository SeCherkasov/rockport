#include <stdio.h>
#include <string.h>

#include "case.h"
#include "twin.h"

// Разбор 0x00828CE9 — SSE-ядро блочного декодера звука.
//
// Тело чистое: читатель, упакованные байты и выход лежат в памяти стенда,
// таблицы коэффициентов (0x0090CDB8, 0x0090CDC8) и строк (0x0090CDD8) — в
// образе, общие для обеих сторон. Наружу оно зовёт только 0x00828C6B на
// блоке 0xEE, и тот тоже чист; обе стороны зовут его по адресу.
//
// Сверяется порядок операций: у оригинала каждое действие — одно `mulss`
// или `addss`, и перестановка сложений меняет последний разряд. Поэтому
// пара на входе берётся и из неудобных долей (0.1, 1/3), и из особых
// значений (ноль со знаком, денормаль, бесконечность, не-число), а
// заголовки блоков — все 255, кроме 0xEE: старшая половина выбирает
// коэффициенты и у оригинала читает за концом четырёхсловных таблиц,
// младшая — строку. Блок 0xEE вставлен в середину потока: после него пара
// и оба курсора перечитываются из читателя.

namespace nfs::audio {
void DecodeSse_828ce9(void* reader);
}  // namespace nfs::audio

namespace {

struct Reader {
    int                  left;    // +0x00
    float                last;    // +0x04
    float                prior;   // +0x08
    const unsigned char* cursor;  // +0x0c
    float*               out;     // +0x10
};

constexpr unsigned kBlocks = 6;
constexpr unsigned kPacked = kBlocks * 15 + 64;
constexpr unsigned kOut = kBlocks * 28 + 8;

// Поток из kBlocks блоков: обычные с заголовком от `head` и телом из
// перемешанных полубайтов; при `withRecord` третий блок — запись 0xEE
// (два слова пары и 0x1C слов выхода, старший байт первым).
void Fill(unsigned char* packed, unsigned head, bool withRecord) {
    unsigned at = 0;
    for (unsigned block = 0; block < kBlocks; ++block) {
        if (withRecord && block == 2) {
            packed[at++] = 0xee;
            for (unsigned word = 0; word < 2 + 0x1c; ++word) {
                const unsigned value =
                    (word * 0x1357u + head * 0x91u) & 0xffffu;
                packed[at++] = static_cast<unsigned char>(value >> 8);
                packed[at++] = static_cast<unsigned char>(value);
            }
            continue;
        }
        const unsigned own = (head + block * 0x35u) & 0xffu;
        packed[at++] = static_cast<unsigned char>(own == 0xee ? 0xed : own);
        for (unsigned index = 0; index < 14; ++index) {
            packed[at++] =
                static_cast<unsigned char>((index * 0x4bu + block * 0x1du +
                                            head * 7u) & 0xffu);
        }
    }
}

int DecodeSseCase() {
    using Fn = void(void*);
    Fn* const original = reinterpret_cast<Fn*>(0x00828ce9u);

    const float starts[][2] = {
        {0.0f, 0.0f},
        {-0.0f, 0.0f},
        {0.1f, 0.3f},
        {1.0f / 3.0f, -2.0f / 3.0f},
        {12345.678f, -0.7f},
        {::nfs::diff::FromBits(0x00000001u), -1.0e-38f},
        {::nfs::diff::kInf, 1.0f},
        {::nfs::diff::kNaN, 0.5f},
        {-32768.0f, 32767.0f},
    };
    const int lefts[] = {0, -1, 1, 0x1c, 0x1c * 3 - 5,
                         static_cast<int>(0x1c * kBlocks)};

    int mismatches = 0;
    unsigned char packed[kPacked];
    float oursOut[kOut];
    float theirsOut[kOut];
    char what[96];

    for (unsigned head = 0; head < 256; ++head) {
        if (head == 0xee) {
            continue;
        }
        for (int record = 0; record < 2; ++record) {
            memset(packed, 0, sizeof packed);
            Fill(packed, head, record != 0);
            for (const auto& start : starts) {
                for (int left : lefts) {
                    // Все заголовки идут полным потоком; прочие длины --
                    // только на четырёх заголовках, иначе разбор долог.
                    if (head % 64 != 1 &&
                        left != static_cast<int>(0x1c * kBlocks)) {
                        continue;
                    }
                    Reader ours = {left, start[0], start[1], packed,
                                   oursOut};
                    Reader theirs = ours;
                    theirs.out = theirsOut;
                    memset(oursOut, 0xcd, sizeof oursOut);
                    memset(theirsOut, 0xcd, sizeof theirsOut);

                    nfs::audio::DecodeSse_828ce9(&ours);
                    original(&theirs);

                    unsigned bits;
                    memcpy(&bits, &start[0], sizeof bits);
                    snprintf(what, sizeof what,
                             "заголовок %02x запись %d остаток %d пара %08x",
                             head, record, left, bits);
                    mismatches += ::nfs::diff::CompareFloats(
                        what, oursOut, theirsOut, kOut);
                    mismatches += ::nfs::diff::CompareWords(
                        what, &ours.left, &theirs.left, 12);
                    const unsigned oursCursor =
                        static_cast<unsigned>(ours.cursor - packed);
                    const unsigned theirsCursor =
                        static_cast<unsigned>(theirs.cursor - packed);
                    mismatches += ::nfs::diff::CompareWords(
                        what, &oursCursor, &theirsCursor, 4);
                    const unsigned oursAt =
                        static_cast<unsigned>(ours.out - oursOut);
                    const unsigned theirsAt =
                        static_cast<unsigned>(theirs.out - theirsOut);
                    mismatches += ::nfs::diff::CompareWords(
                        what, &oursAt, &theirsAt, 4);
                }
            }
        }
    }
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x00828ce9, "DecodeSse_828ce9", DecodeSseCase);
