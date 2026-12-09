#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00778F80 — обход списка кусков с выбором ближайшего касания.
//
// Тело зовёт три вещи, и две из них — сами предметы разбора: зонд по куску
// (0x0076C9B0) и зонд по кадру (0x0076CC10) ходят по своим структурам и
// отвечают в сорокавосьмибайтный блок. Собирать под них правдоподобные данные
// значило бы восстанавливать заодно всё, что они читают, а вопрос здесь не в
// них: 0x00778F80 — это распорядитель. Он выбирает зонд по биту куска, строит
// кадр один раз на вызов, сравнивает кандидата с лучшим, копирует блок и
// считает по нему номер.
//
// Поэтому оба зонда на время разбора подменяются переходом на заглушку стенда
// (`E9 rel32`, пять байт, возвращаются на место сразу после). Заглушка отвечает
// по заранее написанному сценарию: свой вердикт и своего кандидата на каждый
// вызов, а в блок ответа кладёт то, что ей пришло геометрией, — так видно и
// какой зонд был выбран, и с чем он был позван. Подменён при этом общий для
// обеих сторон сосед, и сравнение остаётся честным.
//
// Третий вызов, 0x00767A80, оставлен как есть: он самодостаточен и в образе.
//
// Что стенд после такой подмены не видит: сами зонды. Их соглашения (`ret
// 0x10` и `ret 0x14`), порядок аргументов и восьмибайтный объект {0, 3},
// который им передаётся в `ecx`, читаются по дизассемблеру и здесь не
// проверяются.

namespace nfs::math {
unsigned char NFS_THISCALL TakeNearestContact_778f80(void* self, void* list,
                                                     const float* query);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareInt;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::MakeWritable;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = unsigned char NFS_THISCALL(void*, void*, const float*);

Twin<0x60> g_self;
Twin<0x20> g_list;
Twin<0x40> g_slots;
Twin<0x100> g_pieces;
Twin<0x80> g_tables;

const unsigned kPieceSize = 0x40u;
const unsigned kTableSize = 0x40u;

// Сценарий заглушки: по строке на вызов зонда.
struct Answer {
    unsigned char verdict;
    float candidate;
    unsigned char tag;
};

Answer g_answers[8];
unsigned g_answerCount = 0;
unsigned g_calls = 0;
// Слот конца списка той стороны, что сейчас исполняется, и признак того, что
// на первом же вызове его надо подвинуть: конец оригинал перечитывает каждый
// виток, и увидеть это можно только чужой записью посреди обхода.
unsigned char** g_endSlot = nullptr;
bool g_growOnFirstCall = false;
// Читать ли кадр, построенный 0x00767A80: см. StubFramed.
bool g_readFrame = true;

unsigned char Deliver(void* out, float* candidate, unsigned kind,
                      const float* geometry, unsigned words) {
    unsigned char* const block = static_cast<unsigned char*>(out);
    const unsigned char before2c = block[0x2c];
    const unsigned char before2d = block[0x2d];
    memset(block, 0xa5, 48);

    const unsigned index = g_calls < g_answerCount ? g_calls : g_answerCount - 1;
    const Answer& answer = g_answers[index];
    ++g_calls;

    for (unsigned i = 0; i < words && i < 10u; ++i) {
        memcpy(block + i * 4u, geometry + i, sizeof(float));
    }
    block[0x28] = static_cast<unsigned char>(kind);
    block[0x29] = static_cast<unsigned char>(g_calls - 1u);
    // Сложением, а не присваиванием: если бы тело перестало чистить этот байт,
    // сюда пришла бы заливка, и номер ниже посчитался бы по другому смещению.
    block[0x2c] = static_cast<unsigned char>(before2c + answer.tag);
    block[0x2d] = before2d;

    *candidate = answer.candidate;

    if (g_growOnFirstCall && g_calls == 1u && g_endSlot != nullptr) {
        *g_endSlot += 4;
    }
    return answer.verdict;
}

unsigned char NFS_THISCALL StubDirect(void*, const float* query, void*,
                                      void* out, float* candidate) {
    return Deliver(out, candidate, 0x11u, query, 3u);
}

unsigned char NFS_THISCALL StubFramed(void*, const float* frame,
                                      const float* shifted, void*, void* out,
                                      float* candidate) {
    float geometry[10];
    // Кадр читается только там, где запрос обычный. На особых значениях
    // 0x00767A80 дописывает не все шестнадцать ячеек, и непрописанные у двух
    // сторон разные: это мусор их собственных кадров, а не расхождение подмены.
    geometry[0] = g_readFrame ? frame[0] : 0.0f;
    geometry[1] = g_readFrame ? frame[5] : 0.0f;
    for (unsigned i = 0; i < 6u; ++i) {
        geometry[2 + i] = shifted[i];
    }
    return Deliver(out, candidate, 0x22u, geometry, 8u);
}

unsigned char g_savedDirect[5];
unsigned char g_savedFramed[5];
bool g_patched = false;

bool PatchJump(unsigned address, const void* target, unsigned char* saved) {
    if (!MakeWritable(address, 16)) {
        return false;
    }
    memcpy(saved, reinterpret_cast<const void*>(address), 5);
    unsigned char code[5] = {0xe9, 0x00, 0x00, 0x00, 0x00};
    const int relative = static_cast<int>(
        static_cast<const char*>(target) -
        reinterpret_cast<const char*>(address + 5u));
    memcpy(code + 1, &relative, sizeof relative);
    memcpy(reinterpret_cast<void*>(address), code, sizeof code);
    return true;
}

void PatchProbes() {
    const void* const direct = reinterpret_cast<const void*>(&StubDirect);
    const void* const framed = reinterpret_cast<const void*>(&StubFramed);
    g_patched = PatchJump(0x0076c9b0u, direct, g_savedDirect) &&
                PatchJump(0x0076cc10u, framed, g_savedFramed);
    if (!g_patched) {
        printf("    зонды не открылись на запись\n");
    }
}

void RestoreProbes() {
    if (g_patched) {
        memcpy(reinterpret_cast<void*>(0x0076c9b0u), g_savedDirect, 5);
        memcpy(reinterpret_cast<void*>(0x0076cc10u), g_savedFramed, 5);
        g_patched = false;
    }
}

float g_query[4];

void Reset(unsigned pieces, float shift) {
    g_self.Fill(0x4b);
    g_list.Fill(0x4b);
    g_slots.Fill(0x4b);
    g_pieces.Fill(0x4b);
    g_tables.Fill(0x4b);

    g_self.Seed(0x34u, shift);
    // Младший бит взведён нарочно: тело гасит его в самом начале, и на чётной
    // затравке это гашение ненаблюдаемо.
    g_self.SeedWord(0x30u, 0x30303031u);

    for (unsigned i = 0; i < pieces; ++i) {
        g_slots.SeedPointer(i * 4u, g_pieces, i * kPieceSize);
        g_pieces.SeedPointer(i * kPieceSize + 0x1cu, g_tables,
                             (i % 2u) * kTableSize);
    }
    for (unsigned t = 0; t < 2u; ++t) {
        g_tables.SeedShort(t * kTableSize + 0x02u, 0x04);
        g_tables.SeedShort(t * kTableSize + 0x06u, 0x08);
        for (unsigned w = 0; w < 8u; ++w) {
            g_tables.SeedWord(t * kTableSize + 0x1cu + w * 4u,
                              0xa0000000u + t * 0x10000u + w);
        }
    }

    g_list.SeedPointer(0x04u, g_slots, 0u);
    g_list.SeedPointer(0x08u, g_slots, pieces * 4u);
    g_growOnFirstCall = false;
    g_readFrame = true;
    g_answerCount = 0;
}

void Flag(unsigned piece, unsigned char value) {
    g_pieces.SeedByte(piece * kPieceSize + 0x12u, value);
}

void Say(unsigned char verdict, float candidate, unsigned char tag) {
    g_answers[g_answerCount].verdict = verdict;
    g_answers[g_answerCount].candidate = candidate;
    g_answers[g_answerCount].tag = tag;
    ++g_answerCount;
}

int Run(const char* what, unsigned label, float x, float y, float z) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);
    if (g_answerCount == 0) {
        Say(0u, 0.0f, 0u);
    }

    g_query[0] = x;
    g_query[1] = y;
    g_query[2] = z;
    g_query[3] = 0.0f;

    g_calls = 0;
    g_endSlot = reinterpret_cast<unsigned char**>(
        static_cast<char*>(g_list.Ours()) + 0x08);
    ResetCoprocessor();
    const int ours = nfs::math::TakeNearestContact_778f80(
        g_self.Ours(), g_list.Ours(), g_query);

    g_calls = 0;
    g_endSlot = reinterpret_cast<unsigned char**>(
        static_cast<char*>(g_list.Theirs()) + 0x08);
    ResetCoprocessor();
    const int theirs = nfs::OriginalAt<Fn>(0x00778f80u)(
        g_self.Theirs(), g_list.Theirs(), g_query);

    int bad = CompareInt(name, label, ours, theirs);
    bad += g_self.Compare(name);
    bad += g_list.Compare(name);
    bad += g_slots.Compare(name);
    bad += g_pieces.Compare(name);
    bad += g_tables.Compare(name);
    return bad;
}

int ContactCase() {
    PatchProbes();
    if (!g_patched) {
        return 1;
    }

    int bad = 0;
    unsigned label = 0;

    // Пустой список: до зондов дело не доходит вовсе, а бит всё равно гасится.
    Reset(0u, 0.5f);
    bad += Run("список пуст", label++, 1.0f, 2.0f, 3.0f);

    // Один кусок каждым из двух путей, с ответом «нет» и с ответом «да».
    for (unsigned flag = 0; flag < 4u; ++flag) {
        for (unsigned verdict = 0; verdict < 2u; ++verdict) {
            Reset(1u, 0.5f);
            Flag(0u, static_cast<unsigned char>(flag));
            Say(static_cast<unsigned char>(verdict), 2.5f, 1u);
            bad += Run("один кусок", label++, 1.0f, 2.0f, 3.0f);
        }
    }

    // Три куска: кандидаты по убыванию, по возрастанию и вперемешку. Держится
    // только строго меньший, поэтому порядок виден по тому, чей блок осел.
    {
        static const float kRuns[][3] = {
            {3.0f, 2.0f, 1.0f}, {1.0f, 2.0f, 3.0f}, {2.0f, 1.0f, 3.0f},
            {1.0f, 1.0f, 1.0f}, {2.0f, 2.0f, 1.0f},
        };
        for (unsigned r = 0; r < sizeof(kRuns) / sizeof(kRuns[0]); ++r) {
            for (unsigned mix = 0; mix < 3u; ++mix) {
                Reset(3u, 0.25f);
                for (unsigned p = 0; p < 3u; ++p) {
                    const bool framed = mix == 1u || (mix == 2u && (p & 1u));
                    Flag(p, framed ? 1u : 0u);
                    Say(1u, kRuns[r][p], static_cast<unsigned char>(p + 1u));
                }
                bad += Run("три куска", label++, 1.0f, 2.0f, 3.0f);
            }
        }
    }

    // Отказ посреди обхода: «нет» не трогает ни лучшего, ни ответа.
    {
        Reset(3u, 0.25f);
        Flag(0u, 0u);
        Flag(1u, 1u);
        Flag(2u, 0u);
        Say(1u, 2.0f, 1u);
        Say(0u, 0.5f, 2u);
        Say(1u, 3.0f, 3u);
        bad += Run("отказ посреди", label++, 1.0f, 2.0f, 3.0f);
    }

    // Ширина сравнения у второго зонда. Разность кандидата и сдвига считается
    // на стеке сопроцессора и сравнивается **неокруглённой**, а в слот идёт
    // округлённая: `fst`, не `fstp`. Пара подобрана так, что точная разность
    // меньше лучшего, а её округление ему ровно равно.
    {
        const float exact = 1.295331f;
        const float shift = 1.6851267e-07f;
        const float rounded = 1.29533088f;
        Reset(2u, shift);
        Flag(0u, 0u);
        Flag(1u, 1u);
        Say(1u, rounded, 1u);
        Say(1u, exact, 2u);
        bad += Run("ширина разности", label++, 1.0f, 2.0f, 3.0f);

        // И зеркало: тот же порядок, но кадровый кусок первым.
        Reset(2u, shift);
        Flag(0u, 1u);
        Flag(1u, 0u);
        Say(1u, exact, 1u);
        Say(1u, rounded, 2u);
        bad += Run("ширина разности наоборот", label++, 1.0f, 2.0f, 3.0f);
    }

    // Особые значения кандидата: не-число оригинал не берёт никогда, потому
    // что `jp` уводит несравнимое туда же, куда «больше» и «равно».
    for (unsigned v = 0; v < kValueCount; ++v) {
        for (unsigned framed = 0; framed < 2u; ++framed) {
            Reset(2u, 0.25f);
            Flag(0u, framed ? 1u : 0u);
            Flag(1u, framed ? 0u : 1u);
            Say(1u, kValues[v], 1u);
            Say(1u, 4.0f, 2u);
            bad += Run("особый кандидат", label++, 1.0f, 2.0f, 3.0f);

            Reset(2u, 0.25f);
            Flag(0u, framed ? 1u : 0u);
            Flag(1u, framed ? 0u : 1u);
            Say(1u, 4.0f, 1u);
            Say(1u, kValues[v], 2u);
            bad += Run("особый кандидат вторым", label++, 1.0f, 2.0f, 3.0f);
        }
    }

    // Особые значения в самом запросе и в сдвиге: они уходят в построение
    // кадра, а оттуда — в блок ответа.
    for (unsigned v = 0; v < kValueCount; ++v) {
        Reset(1u, 0.25f);
        Flag(0u, 1u);
        Say(1u, 2.0f, 1u);
        g_readFrame = false;
        bad += Run("особый запрос", label++, kValues[v], 2.0f, 3.0f);

        Reset(1u, 0.25f);
        Flag(0u, 1u);
        Say(1u, 2.0f, 1u);
        g_readFrame = false;
        bad += Run("особый запрос по y", label++, 1.0f, kValues[v], 3.0f);

        Reset(1u, kValues[v]);
        Flag(0u, 1u);
        Say(1u, 2.0f, 1u);
        g_readFrame = false;
        bad += Run("особый сдвиг", label++, 1.0f, 2.0f, 3.0f);
    }

    // Номер, который считается по байту, приехавшему с копией: разные значения
    // байта дают разные слова таблицы.
    for (unsigned tag = 0; tag < 4u; ++tag) {
        Reset(2u, 0.25f);
        Flag(0u, 0u);
        Flag(1u, 1u);
        Say(1u, 3.0f, static_cast<unsigned char>(tag));
        Say(1u, 1.0f, static_cast<unsigned char>(tag + 1u));
        bad += Run("номер по байту", label++, 1.0f, 2.0f, 3.0f);
    }

    // Конец списка перечитывается каждый виток: заглушка удлиняет список на
    // первом же вызове, и второй кусок обходится только потому, что конец
    // прочитан заново.
    {
        Reset(2u, 0.25f);
        g_list.SeedPointer(0x08u, g_slots, 4u);
        Flag(0u, 0u);
        Flag(1u, 0u);
        Say(1u, 3.0f, 1u);
        Say(1u, 1.0f, 2u);
        g_growOnFirstCall = true;
        bad += Run("конец списка вырос", label++, 1.0f, 2.0f, 3.0f);
    }

    RestoreProbes();
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00778f80, "TakeNearestContact", ContactCase);
