#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom18.cpp — пяти подмен восемнадцатой полосы:
// две развёртки кватерниона в аффинное преобразование (простая и со шкалой по
// строкам), выбор самой длинной строки матрицы в плоскости земли, разбор трёх
// восьмибайтовых записей коротких слов в три строки по четыре и толкание
// отсчёта в кольцевые буферы со скользящим средним.
//
// Наружу полоса не зовёт вовсе, и годится стенду целиком. Из образа берутся
// три числа: ноль по 0x00890968, единица по 0x0089096C и одна сто двадцать
// восьмая по 0x00905CF4.
//
// Что здесь надо проверить нарочно:
//
// **Полярность у выбора строки.** Все четыре сравнения там стоя́т маской 0x1 с
// `jne` (0x00499A05, 0x00499A14, 0x00499A4D, 0x00499A5B). Маска берёт один C0,
// то есть ветвление идёт по нулю, и «несравнимы» уходит вместе с «меньше»:
// длина, которая не число, проигрывает всякое сравнение, и ответ доходит до
// последней строки. Обычное `>=` в C++ отвечает ровно так же, и проверяется
// это не рассуждением, а прогоном с не-числом в каждой из трёх строк.
//
// **Слово, прошедшее через сопроцессор.** Отсчёт кладётся в свой буфер
// целочисленным `mov [esi],edx` (0x00653D5F), а отметка — через стек
// сопроцессора, `fld`/`fstp` (0x00653D65, 0x00653D6D). Для числа разницы нет,
// для сигнального не-числа есть: проход через сопроцессор гасит его в тихое.
// Оба слота сравниваются побайтно, и сигнальный NaN в наборе входов есть.
//
// **Кольцо должно завернуться.** Скользящее среднее проверяется не одним
// вызовом, а цепочкой: буфер на четыре слота и окно, которое отбрасывает
// половину, прогоняются двенадцатью толчками подряд, так что и курсор чтения,
// и курсор записи обходят кольцо по три раза. Обе стороны идут по своей копии
// состояния, и сравнивается всё: объект, оба буфера и счётчики.

namespace nfs::math {

void NFS_THISCALL QuaternionArgsToAffine(void* self, float first, float second,
                                         float third, float fourth,
                                         int placeAlong, int placeAcross,
                                         int placeThrough);
void NFS_THISCALL ScaledQuaternionArgsToAffine(
    void* self, float scaleAlong, float scaleAcross, float scaleThrough,
    float first, float second, float third, float fourth, int placeAlong,
    int placeAcross, int placeThrough);
void PickLongestRowXZ(const void* rows, void* result, void* which);
void NFS_THISCALL ExpandShortTriplesFromBase(const void* self, unsigned index,
                                             const void* base, void* result);
void NFS_THISCALL PushStampedSampleAndAverage(void* self, float value,
                                              float stamp);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x80> g_self;
Twin<0x80> g_rows;
Twin<0x80> g_out;
Twin<0x20> g_which;
Twin<0x40> g_values;
Twin<0x40> g_stamps;

void ResetAll() {
    g_self.Fill(0xcd);
    g_rows.Fill(0xa5);
    g_out.Fill(0x3c);
    g_which.Fill(0x5a);
    g_values.Fill(0x93);
    g_stamps.Fill(0x6e);
}

const float kPlain[] = {0.1f,  -0.3f, 0.35f,  0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,   3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f, 100.0f, -0.6f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// ---------------------------------------------------------- 0x00494110

int QuaternionArgsToAffineCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float, int, int,
                                 int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00494110u);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        const float a = kPlain[base];
        const float b = kPlain[(base + 5) % kPlainCount];
        const float c = kPlain[(base + 9) % kPlainCount];
        const float d = kPlain[(base + 13) % kPlainCount];
        const int along = static_cast<int>(0x40000000u + base);
        const int across = static_cast<int>(0xbf800000u - base);
        const int through = static_cast<int>(base * 0x01010101u);

        nfs::math::QuaternionArgsToAffine(g_self.Ours(), a, b, c, d, along,
                                          across, through);
        original(g_self.Theirs(), a, b, c, d, along, across, through);
        snprintf(name, sizeof name, "QuaternionArgsToAffine[%u]", base);
        bad += g_self.Compare(name);
    }

    // Особые значения — по одному на прогон: четыре составляющие сходятся в
    // одно выражение, и на двух не-числах ответ выбирает x87.
    for (unsigned base = 0; base < kValueCount; ++base) {
        ResetAll();
        float parts[4];
        for (unsigned p = 0; p < 4; ++p) {
            parts[p] = kPlain[(base + p * 3) % kPlainCount];
        }
        parts[base % 4] = kValues[base];

        nfs::math::QuaternionArgsToAffine(g_self.Ours(), parts[0], parts[1],
                                          parts[2], parts[3], 0, 0, 0);
        original(g_self.Theirs(), parts[0], parts[1], parts[2], parts[3], 0, 0,
                 0);
        snprintf(name, sizeof name, "QuaternionArgsToAffine.special[%u]", base);
        bad += g_self.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00493FF0

int ScaledQuaternionArgsToAffineCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float, float,
                                 float, float, int, int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00493ff0u);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        ResetAll();
        const float sa = kPlain[(base + 2) % kPlainCount];
        const float sb = kPlain[(base + 6) % kPlainCount];
        const float sc = kPlain[(base + 10) % kPlainCount];
        const float a = kPlain[base];
        const float b = kPlain[(base + 5) % kPlainCount];
        const float c = kPlain[(base + 9) % kPlainCount];
        const float d = kPlain[(base + 13) % kPlainCount];

        nfs::math::ScaledQuaternionArgsToAffine(g_self.Ours(), sa, sb, sc, a, b,
                                                c, d, 1, 2, 3);
        original(g_self.Theirs(), sa, sb, sc, a, b, c, d, 1, 2, 3);
        snprintf(name, sizeof name, "ScaledQuaternionArgsToAffine[%u]", base);
        bad += g_self.Compare(name);
    }

    for (unsigned base = 0; base < kValueCount; ++base) {
        ResetAll();
        float parts[7];
        for (unsigned p = 0; p < 7; ++p) {
            parts[p] = kPlain[(base + p * 3) % kPlainCount];
        }
        parts[base % 7] = kValues[base];

        nfs::math::ScaledQuaternionArgsToAffine(g_self.Ours(), parts[0],
                                                parts[1], parts[2], parts[3],
                                                parts[4], parts[5], parts[6],
                                                0, 0, 0);
        original(g_self.Theirs(), parts[0], parts[1], parts[2], parts[3],
                 parts[4], parts[5], parts[6], 0, 0, 0);
        snprintf(name, sizeof name, "ScaledQuaternionArgsToAffine.special[%u]",
                 base);
        bad += g_self.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00499990

int PickLongestRowXZCase() {
    using Fn = void(const void*, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00499990u);

    int bad = 0;
    char name[72];

    // Решётка длин: каждая из трёх строк по очереди становится самой длинной,
    // и равенство двух длин тоже проверяется — ничья уходит ранней строке.
    const float kSpread[] = {1.0f, 2.0f, 3.0f, 2.0f, 1.0f, 1.0f};
    for (unsigned turn = 0; turn < 6; ++turn) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            ResetAll();
            for (unsigned row = 0; row < 3; ++row) {
                const float weight = kSpread[(turn + row * 2) % 6];
                g_rows.Seed(row * 0x10 + 0x00,
                            kPlain[(base + row) % kPlainCount] * weight);
                g_rows.Seed(row * 0x10 + 0x08,
                            kPlain[(base + row + 4) % kPlainCount] * weight);
            }
            nfs::math::PickLongestRowXZ(g_rows.Ours(), g_out.Ours(),
                                        g_which.Ours());
            original(g_rows.Theirs(), g_out.Theirs(), g_which.Theirs());
            snprintf(name, sizeof name, "PickLongestRowXZ[%u.%u]", turn, base);
            bad += g_out.Compare(name);
            bad += g_which.Compare(name);
            bad += g_rows.Compare(name);
        }
    }

    // Не-число в каждой из шести ячеек по очереди: длина, которая не число,
    // обязана проиграть все сравнения и увести ответ на последнюю строку.
    for (unsigned cell = 0; cell < 6; ++cell) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            ResetAll();
            for (unsigned row = 0; row < 3; ++row) {
                g_rows.Seed(row * 0x10 + 0x00,
                            kPlain[(base + row) % kPlainCount]);
                g_rows.Seed(row * 0x10 + 0x08,
                            kPlain[(base + row + 4) % kPlainCount]);
            }
            g_rows.Seed((cell / 2) * 0x10 + (cell % 2) * 8, kValues[base]);

            nfs::math::PickLongestRowXZ(g_rows.Ours(), g_out.Ours(),
                                        g_which.Ours());
            original(g_rows.Theirs(), g_out.Theirs(), g_which.Theirs());
            snprintf(name, sizeof name, "PickLongestRowXZ.special[%u.%u]", cell,
                     base);
            bad += g_out.Compare(name);
            bad += g_which.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00762530

int ExpandShortTriplesFromBaseCase() {
    using Fn = void NFS_THISCALL(const void*, unsigned, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00762530u);

    const short kWords[] = {0,     1,      -1,    0x7fff, static_cast<short>(0x8000),
                            0x0100, -0x0100, 0x1234, -0x4321, 0x00ff};
    const unsigned kWordCount = sizeof(kWords) / sizeof(kWords[0]);

    int bad = 0;
    char name[72];

    for (unsigned base = 0; base < kWordCount; ++base) {
        for (unsigned index = 0; index < 3; ++index) {
            ResetAll();
            // Записи лежат подряд по восемь байт, и одно обращение читает
            // двадцать четыре: сеется вся полоса, до которой оно дотянется.
            for (unsigned word = 0; word < 24; ++word) {
                g_self.SeedShort(word * 2,
                                 kWords[(base + word) % kWordCount]);
            }
            for (unsigned part = 0; part < 3; ++part) {
                g_rows.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
            }
            nfs::math::ExpandShortTriplesFromBase(g_self.Ours(), index,
                                                  g_rows.Ours(), g_out.Ours());
            original(g_self.Theirs(), index, g_rows.Theirs(), g_out.Theirs());
            snprintf(name, sizeof name, "ExpandShortTriples[%u.%u]", base,
                     index);
            bad += g_out.Compare(name);
            bad += g_self.Compare(name);
            bad += g_rows.Compare(name);
        }
    }

    // Особые значения в опорной точке: она входит слагаемым в каждую из
    // девяти ячеек.
    for (unsigned base = 0; base < kValueCount; ++base) {
        ResetAll();
        for (unsigned word = 0; word < 24; ++word) {
            g_self.SeedShort(word * 2, kWords[(base + word) % kWordCount]);
        }
        for (unsigned part = 0; part < 3; ++part) {
            g_rows.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
        }
        g_rows.Seed((base % 3) * 4, kValues[base]);

        nfs::math::ExpandShortTriplesFromBase(g_self.Ours(), 0, g_rows.Ours(),
                                              g_out.Ours());
        original(g_self.Theirs(), 0, g_rows.Theirs(), g_out.Theirs());
        snprintf(name, sizeof name, "ExpandShortTriples.special[%u]", base);
        bad += g_out.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x00653D10

// Кольцо на четыре слота: вместимость по +0x05, живых по +0x06, курсор записи
// по +0x07, сумма по +0x08, среднее по +0x0C, буфер значений по +0x10, окно
// по +0x28, курсор чтения по +0x2C, буфер отметок по +0x30.
void SeedRing(unsigned char capacity, float window) {
    g_self.Fill(0xcd);
    g_values.Fill(0x00);
    g_stamps.Fill(0x00);

    g_self.SeedByte(0x05, capacity);
    g_self.SeedByte(0x06, 0);
    g_self.SeedByte(0x07, 0);
    g_self.Seed(0x08, 0.0f);
    g_self.Seed(0x0c, 0.0f);
    g_self.SeedPointer(0x10, g_values);
    g_self.Seed(0x28, window);
    g_self.SeedWord(0x2c, 0);
    g_self.SeedPointer(0x30, g_stamps);
}

// Сравнение обнуляет посаженные слоты указателей — иначе побайтная сверка
// объявила бы расхождением то, что у двух сторон разное по построению, — а
// цепочка толчков идёт дальше по тому же объекту. Поэтому после каждого
// сравнения кольцо перевязывается теми же адресами: посаженное остаётся тем
// же, и следующее сравнение снова их не заметит. Без этого второй толчок
// разыменовывает ноль.
void RelinkRing() {
    void* const valuesOurs = g_values.Ours();
    void* const valuesTheirs = g_values.Theirs();
    void* const stampsOurs = g_stamps.Ours();
    void* const stampsTheirs = g_stamps.Theirs();
    memcpy(static_cast<char*>(g_self.Ours()) + 0x10, &valuesOurs, 4);
    memcpy(static_cast<char*>(g_self.Theirs()) + 0x10, &valuesTheirs, 4);
    memcpy(static_cast<char*>(g_self.Ours()) + 0x30, &stampsOurs, 4);
    memcpy(static_cast<char*>(g_self.Theirs()) + 0x30, &stampsTheirs, 4);
}

int PushStampedSampleAndAverageCase() {
    using Fn = void NFS_THISCALL(void*, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00653d10u);

    int bad = 0;
    char name[72];

    // Цепочки по двенадцать толчков: кольцо на четыре слота обходится трижды,
    // а окно шириной в три отметки отбрасывает старые с четвёртого толчка.
    const float kWindows[] = {0.5f, 3.0f, 100.0f};
    for (unsigned window = 0; window < 3; ++window) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            SeedRing(4, kWindows[window]);
            for (unsigned push = 0; push < 12; ++push) {
                const float value = kPlain[(base + push) % kPlainCount];
                const float stamp = static_cast<float>(push) * 0.7f;

                nfs::math::PushStampedSampleAndAverage(g_self.Ours(), value,
                                                       stamp);
                original(g_self.Theirs(), value, stamp);

                snprintf(name, sizeof name, "PushStamped[%u.%u.%u]", window,
                         base, push);
                bad += g_self.Compare(name);
                bad += g_values.Compare(name);
                bad += g_stamps.Compare(name);
                RelinkRing();
            }
        }
    }

    // Особые значения: сигнальное не-число здесь проверяет настоящее — отсчёт
    // кладётся целым словом, а отметка через сопроцессор, и второй его гасит.
    for (unsigned base = 0; base < kValueCount; ++base) {
        SeedRing(4, 3.0f);
        for (unsigned push = 0; push < 6; ++push) {
            const bool odd = (push % 2) != 0;
            const float value = odd ? kValues[base]
                                    : kPlain[(base + push) % kPlainCount];
            const float stamp = odd ? static_cast<float>(push) * 0.7f
                                    : kValues[base];

            nfs::math::PushStampedSampleAndAverage(g_self.Ours(), value, stamp);
            original(g_self.Theirs(), value, stamp);

            snprintf(name, sizeof name, "PushStamped.special[%u.%u]", base,
                     push);
            bad += g_self.Compare(name);
            bad += g_values.Compare(name);
            bad += g_stamps.Compare(name);
            RelinkRing();
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00494110, "QuaternionArgsToAffine", QuaternionArgsToAffineCase);
NFS_DIFF_CASE(0x00493ff0, "ScaledQuaternionArgsToAffine",
              ScaledQuaternionArgsToAffineCase);
NFS_DIFF_CASE(0x00499990, "PickLongestRowXZ", PickLongestRowXZCase);
NFS_DIFF_CASE(0x00762530, "ExpandShortTriplesFromBase",
              ExpandShortTriplesFromBaseCase);
NFS_DIFF_CASE(0x00653d10, "PushStampedSampleAndAverage",
              PushStampedSampleAndAverageCase);
