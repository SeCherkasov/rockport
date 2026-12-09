#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/curves/curves.cpp — десяти подмен полосы
// 0x00649590..0x0064C500: свёртка значения в диапазон, поиск ближайшей точки,
// привязка к блоку контрольных точек и пять чтений кусочно-линейной кривой.
//
// Полоса тем и отличается от предыдущих, что наружу зовёт: `math::Distance3`
// (0x0045F340), `file::IndexForKey_64bc80` (0x0064BC80) и `BuildSplineBasis`
// (0x006490E0) — все три уже восстановлены, и потому их файлы входят в стенд
// вместе с этим. Сверка от этого только строже: наша сторона проходит через
// наш поиск ключа, оригинальная — через свой, и расхождение между ними
// всплывёт здесь же.
//
// Одного пути в стенде нет намеренно: `Init_6499e0` зовёт `BuildSplineBasis`,
// а тот транспонирует три матрицы через 0x0045ED30 — обёртку над импортом
// `D3DXMatrixTranspose`, которого стенд не разрешает. Сторож постройки по
// 0x009257E0 ставится здесь в единицу, и обе стороны в него упираются;
// проверяется, стало быть, собственная запись полей `Init`, а не постройка
// базиса.
//
// Округление посреди выражения в полосе одно и живое: `fstp DWORD PTR [esp]`
// на 0x0064961B кладёт верхнюю границу зажима округлённой, а сравнение на
// 0x649637 и ответ на 0x649642 читают именно слот. Остальные тела ответ не
// округляют вовсе — `fdivp` и `fadd` уходят в `ret` прямо из `st(0)`, — и
// сравнивать их шире, чем float, стенд обязан там, где ответ идёт дальше в
// арифметику: `ScaledValue` домножает его и усекает, `Evaluate` домножает
// трижды.

namespace nfs::math {

float NFS_THISCALL Clamp_6495f0(void* self, float value);
int NFS_THISCALL NearestIndex_649970(void* self, const float* point);
void NFS_THISCALL Init_6499e0(void* self, void* data);
long double NFS_THISCALL Slope_64bd80(void* self, float value);
long double NFS_THISCALL tEnvelope_GetValue(void* self, float value);
long long NFS_THISCALL ScaledValue_64bfb0(void* self, unsigned index);
long double NFS_THISCALL Value_64c1b0(void* self);
float* NFS_THISCALL tShaker_GetValue(void* self, float* out);
float* EvaluateAt_64c3e0(unsigned index, float* out);
float NFS_THISCALL TotalLength_64cae0(void* self);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareOne;
using ::nfs::diff::kInf;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kQuietValueCount;
using ::nfs::diff::kQuietValues;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::MakeWritable;
using ::nfs::diff::Twin;

// Объект под проверкой, кривая, на которую он ссылается, и приёмник.
Twin<0x200> g_object;
Twin<0x200> g_curve;
Twin<0x40> g_out;

// Данные лежат в середине блока: неудачный поиск ключа отвечает -1, и
// оригинал читает по такому индексу пару ПЕРЕД началом массива. Ошибка на
// единицу в любую сторону видна только по байтам вокруг.
const unsigned kArray = 0x80;

// Ответ снимается во всю ширину регистра, а не в ширину типа. Оригинал
// кладёт в st(0) то, что осталось от `fdivp` или `fadd`, — восемьдесят бит, —
// и сузив обе стороны до float, стенд округлит нашу сам и погасит ровно то
// расхождение, ради которого спрашивает. Значащих байт у `long double` на
// i386 десять; остальные два — набивка до выравнивания.
int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return ::nfs::diff::CompareWords(label, &ours, &theirs, 10);
}

// Тип ответа `Clamp_6495f0` — `float`, и это верно: оригинал возвращает
// перечитанный слот, то есть округлённое число. Но проверить, что и наша
// сторона округляет, можно только прочитав регистр целиком — через прототип
// шире объявленного. Соглашение и стек при этом те же, различается лишь то,
// чем ответ снимается со стека сопроцессора.
using WideThisFloat = long double NFS_THISCALL(void*, float);

void ResetAll() {
    g_object.Fill(0xcd);
    g_curve.Fill(0xa5);
    g_out.Fill(0x5a);
}

// Кривая: указатель на пары по +0x00, число пар по +0x04. Пары лежат в том же
// блоке — так у обеих сторон одинаковы и содержимое, и смещения, а слот
// указателя `Twin` выравнивает сама.
template <unsigned Size>
void SeedCurve(Twin<Size>& block, const float* pairs, int count) {
    block.SeedPointer(0x0, block, kArray);
    block.SeedWord(0x4, static_cast<unsigned>(count));
    for (int index = 0; index < count * 2; ++index) {
        block.Seed(kArray + static_cast<unsigned>(index) * 4, pairs[index]);
    }
}

// Та же кривая, но одна на две стороны: запись таблицы игры по 0x00925AA0
// общая, и указатель в ней обязан вести в одно и то же место.
unsigned char g_flatCurve[0x200];

void SeedFlatCurve(const float* pairs, int count) {
    memset(g_flatCurve, 0xcd, sizeof g_flatCurve);
    float* const rows = reinterpret_cast<float*>(g_flatCurve + kArray);
    void* const at = rows;
    memcpy(g_flatCurve + 0x0, &at, sizeof at);
    memcpy(g_flatCurve + 0x4, &count, sizeof count);
    for (int index = 0; index < count * 2; ++index) {
        rows[index] = pairs[index];
    }
}

// Три набора пар. Обычный — строго возрастающие ключи; плоский — с равными
// соседями, то есть с нулём в знаменателе наклона; дикий — с не-числом и
// бесконечностью среди ключей, потому что оба сравнения диапазона стоя́т на
// масках `fnstsw`, и «несравнимы» уходит у них в разные стороны.
const float kPairsPlain[] = {
    0.0f, 1.0f, 1.0f, 3.0f, 2.0f, -2.0f, 3.0f, 0.5f, 4.0f, 7.0f,
};
const float kPairsFlat[] = {
    0.0f, 1.0f, 0.0f, 3.0f, 1.0f, -2.0f, 1.0f, 0.5f, 2.0f, 7.0f,
};
const float kPairsWild[] = {
    -1e30f, 1.0f, 0.0f, kInf, 1e-30f, kNaN, 0.5f, kNegZero, 1e30f, 2.0f,
};
const int kPairCount = 5;

const float* const kPairSets[] = {kPairsPlain, kPairsFlat, kPairsWild};
const unsigned kPairSetCount = sizeof(kPairSets) / sizeof(kPairSets[0]);

// Значения, которыми кривая спрашивается: особые из общего набора и десяток
// обычных по обе стороны от каждого узла.
const float kQueries[] = {
    -1.0f, -0.0f,   0.0f,  1e-30f, 0.5f,  1.0f,  1.5f,   2.0f,
    2.5f,  3.0f,    3.5f,  4.0f,   4.5f,  1e30f, kInf,   kNegInf,
    kNaN,  kNegZero, 0.25f, 2.75f, -1e30f, 7.5f,
};
const unsigned kQueryCount = sizeof(kQueries) / sizeof(kQueries[0]);

// ---------------------------------------------------------- 0x006495F0

int ClampCase() {
    WideThisFloat* const original = nfs::OriginalAt<WideThisFloat>(0x006495f0);
    WideThisFloat* const ours =
        reinterpret_cast<WideThisFloat*>(&nfs::math::Clamp_6495f0);

    // Вид 0 уходит в 0x0045DAC0 — вещественный остаток; вид 1 зажимает;
    // всё прочее отдаёт значение как есть. Проверяются все три.
    const unsigned kinds[] = {0u, 1u, 2u, 0xffffffffu};

    int bad = 0;
    unsigned label = 0;
    for (unsigned k = 0; k < sizeof(kinds) / sizeof(kinds[0]); ++k) {
        for (unsigned i = 0; i < kQuietValueCount; ++i) {
            for (unsigned j = 0; j < 3; ++j) {
                ResetAll();
                g_object.SeedWord(0x04, kinds[k]);
                g_object.Seed(0x0c, kQuietValues[(i + j * 5) % kQuietValueCount]);
                g_object.Seed(0x10, kQuietValues[(i + j * 9) % kQuietValueCount]);

                const long double left = ours(g_object.Ours(), kQuietValues[i]);
                const long double right =
                    original(g_object.Theirs(), kQuietValues[i]);

                bad += CompareWide("Clamp", label, left, right);
                char name[64];
                snprintf(name, sizeof name, "Clamp[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }

    // Обычные числа у самой границы: верхняя граница округляется в слоте, а
    // сравнение с нею идёт по этому же слоту, так что разница между широким и
    // округлённым видна только на значении, севшем ровно на неё.
    const float bounds[] = {1.0f, 100.0f, 1e-7f, 0.3f, -2.5f};
    const float points[] = {1.0f, 0.9999999f, 1.0000001f, 100.0f, 99.999992f,
                            0.3f, 0.29999998f, -2.5f, 0.0f, 1e-7f};
    for (unsigned b = 0; b < sizeof(bounds) / sizeof(bounds[0]); ++b) {
        for (unsigned p = 0; p < sizeof(points) / sizeof(points[0]); ++p) {
            ResetAll();
            g_object.SeedWord(0x04, 1u);
            g_object.Seed(0x0c, bounds[b]);
            g_object.Seed(0x10, -bounds[b]);

            const long double left = ours(g_object.Ours(), points[p]);
            const long double right = original(g_object.Theirs(), points[p]);
            bad += CompareWide("Clamp", label++, left, right);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x00649970

int NearestIndexCase() {
    using Fn = int NFS_THISCALL(void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00649970);

    const unsigned short counts[] = {0, 1, 2, 3, 5};

    int bad = 0;
    unsigned label = 0;
    for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
        for (unsigned q = 0; q < kQuietValueCount; ++q) {
            ResetAll();
            g_object.SeedShort(0x1e, static_cast<short>(counts[c]));
            g_object.SeedPointer(0x24, g_object, kArray);
            // Точки идут шестнадцатибайтовым шагом, а Distance3 читает три
            // слова из четырёх: четвёртое обязано остаться заливкой.
            for (unsigned p = 0; p < 5; ++p) {
                for (unsigned w = 0; w < 3; ++w) {
                    g_object.Seed(kArray + p * 0x10 + w * 4,
                                  kQuietValues[(q + p * 3 + w * 7) %
                                               kQuietValueCount]);
                }
            }

            float query[4] = {
                kQuietValues[q],
                kQuietValues[(q + 4) % kQuietValueCount],
                kQuietValues[(q + 8) % kQuietValueCount],
                0.0f,
            };

            const int ours =
                nfs::math::NearestIndex_649970(g_object.Ours(), query);
            const int theirs = original(g_object.Theirs(), query);

            bad += CompareInt("NearestIndex", label, ours, theirs);
            char name[64];
            snprintf(name, sizeof name, "NearestIndex[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x006499E0

int InitCase() {
    using Fn = void NFS_THISCALL(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006499e0);

    // Сторож постройки базиса: без единицы обе стороны уйдут в
    // 0x0045ED30 — обёртку над импортом, которого в стенде нет.
    if (!MakeWritable(0x009257e0u, 0x10u)) {
        printf("    Init: не открыть 0x009257E0\n");
        return 1;
    }
    *reinterpret_cast<unsigned*>(0x009257e0u) = 1u;

    // Блок данных общий: `Init` только кладёт его адрес в поля, и разными у
    // двух сторон эти поля быть не должны.
    static unsigned char data[0x40];
    memset(data, 0x33, sizeof data);

    const unsigned tags[] = {0u, 1u, 0xffffffffu};

    int bad = 0;
    unsigned label = 0;
    for (unsigned t = 0; t < sizeof(tags) / sizeof(tags[0]); ++t) {
        ResetAll();
        g_object.SeedWord(0x08, tags[t]);

        nfs::math::Init_6499e0(g_object.Ours(), data);
        original(g_object.Theirs(), data);

        char name[64];
        snprintf(name, sizeof name, "Init[%u]", label++);
        bad += g_object.Compare(name);
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064BD80

int SlopeCase() {
    WideThisFloat* const original = nfs::OriginalAt<WideThisFloat>(0x0064bd80);

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (int count = 1; count <= kPairCount; ++count) {
            for (unsigned q = 0; q < kQueryCount; ++q) {
                ResetAll();
                SeedCurve(g_object, kPairSets[s], count);

                const long double ours =
                    nfs::math::Slope_64bd80(g_object.Ours(), kQueries[q]);
                const long double theirs =
                    original(g_object.Theirs(), kQueries[q]);

                bad += CompareWide("Slope", label, ours, theirs);
                char name[64];
                snprintf(name, sizeof name, "Slope[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064BDF0

int InterpolateCase() {
    WideThisFloat* const original = nfs::OriginalAt<WideThisFloat>(0x0064bdf0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (int count = 1; count <= kPairCount; ++count) {
            for (unsigned q = 0; q < kQueryCount; ++q) {
                ResetAll();
                SeedCurve(g_object, kPairSets[s], count);

                const long double ours =
                    nfs::math::tEnvelope_GetValue(g_object.Ours(), kQueries[q]);
                const long double theirs =
                    original(g_object.Theirs(), kQueries[q]);

                bad += CompareWide("Interpolate", label, ours, theirs);
                char name[64];
                snprintf(name, sizeof name, "Interpolate[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064BFB0

int ScaledValueCase() {
    using Fn = long long NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064bfb0);

    // Шаг записи — четыре байта, а не размер записи: оригинал берёт поля по
    // `[esi+edi*4+…]`. Проверяются оба доступных индекса.
    const unsigned indices[] = {0u, 1u};
    const float scales[] = {1.0f, -1.0f, 0.5f, 1e7f, 1e-7f, kNaN, kInf, 0.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (unsigned x = 0; x < sizeof(indices) / sizeof(indices[0]); ++x) {
            for (unsigned c = 0; c < sizeof(scales) / sizeof(scales[0]); ++c) {
                for (unsigned q = 0; q < kQueryCount; ++q) {
                    ResetAll();
                    SeedCurve(g_curve, kPairSets[s], kPairCount);
                    const unsigned base = indices[x] * 4;
                    g_object.SeedPointer(base, g_curve);
                    g_object.Seed(base + 0x0c, kQueries[q]);
                    g_object.Seed(base + 0x18, scales[c]);

                    const long long ours = nfs::math::ScaledValue_64bfb0(
                        g_object.Ours(), indices[x]);
                    const long long theirs =
                        original(g_object.Theirs(), indices[x]);

                    char name[64];
                    snprintf(name, sizeof name, "ScaledValue[%u]", label++);
                    bad += ::nfs::diff::CompareWords(name, &ours, &theirs,
                                                     sizeof ours);
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064C1B0

int ValueCase() {
    using Fn = long double NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064c1b0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (unsigned q = 0; q < kQueryCount; ++q) {
            for (unsigned empty = 0; empty < 2; ++empty) {
                ResetAll();
                SeedCurve(g_curve, kPairSets[s], kPairCount);
                if (empty != 0) {
                    g_object.SeedNull(0x10);
                } else {
                    g_object.SeedPointer(0x10, g_curve);
                }
                g_object.Seed(0x14, kQueries[q]);

                const long double ours =
                    nfs::math::Value_64c1b0(g_object.Ours());
                const long double theirs = original(g_object.Theirs());

                bad += CompareWide("Value", label, ours, theirs);
                char name[64];
                snprintf(name, sizeof name, "Value[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064C270

int EvaluateCase() {
    using Fn = float* NFS_THISCALL(void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064c270);

    // Ворота — младший бит усечённого произведения +0x1C на +0x14: нечётное,
    // и множителем становится ноль вместо кривой. Счётчики подобраны так,
    // чтобы бит был и тем, и другим.
    const float counters[] = {0.0f, 1.0f, 2.0f, 3.0f, 2.5f, -1.0f, 1e30f, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (unsigned c = 0; c < sizeof(counters) / sizeof(counters[0]); ++c) {
            for (unsigned q = 0; q < kQueryCount; ++q) {
                for (unsigned empty = 0; empty < 2; ++empty) {
                    ResetAll();
                    SeedCurve(g_curve, kPairSets[s], kPairCount);
                    if (empty != 0) {
                        g_object.SeedNull(0x10);
                    } else {
                        g_object.SeedPointer(0x10, g_curve);
                    }
                    g_object.Seed(0x00, kQueries[q]);
                    g_object.Seed(0x04, kQueries[(q + 5) % kQueryCount]);
                    g_object.Seed(0x08, kQueries[(q + 11) % kQueryCount]);
                    g_object.Seed(0x14, kQueries[q]);
                    g_object.Seed(0x1c, counters[c]);

                    float* const ours = nfs::math::tShaker_GetValue(
                        g_object.Ours(),
                        reinterpret_cast<float*>(g_out.Ours()));
                    float* const theirs = original(
                        g_object.Theirs(),
                        reinterpret_cast<float*>(g_out.Theirs()));

                    char name[64];
                    snprintf(name, sizeof name, "Evaluate[%u]", label++);
                    if (ours != reinterpret_cast<float*>(g_out.Ours()) ||
                        theirs != reinterpret_cast<float*>(g_out.Theirs())) {
                        printf("    %s: ответом должен быть приёмник\n", name);
                        ++bad;
                    }
                    bad += g_out.Compare(name);
                    bad += g_object.Compare(name);
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064C3E0

int EvaluateAtCase() {
    using Fn = float*(unsigned, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064c3e0);

    // Таблица лежит за концом сырых байт `.data`, и она одна на две стороны:
    // сеется один раз, а расходятся только приёмники.
    if (!MakeWritable(0x00925aa0u, 0x100u)) {
        printf("    EvaluateAt: не открыть 0x00925AA0\n");
        return 1;
    }

    const unsigned indices[] = {0u, 1u, 3u};
    const float counters[] = {0.0f, 1.0f, 2.0f, 3.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < kPairSetCount; ++s) {
        for (unsigned x = 0; x < sizeof(indices) / sizeof(indices[0]); ++x) {
            for (unsigned c = 0; c < sizeof(counters) / sizeof(counters[0]); ++c) {
                for (unsigned q = 0; q < kQueryCount; ++q) {
                    ResetAll();
                    SeedFlatCurve(kPairSets[s], kPairCount);

                    unsigned char* const row = reinterpret_cast<unsigned char*>(
                        0x00925aa0u + indices[x] * 0x20u);
                    memset(row, 0xcd, 0x20);
                    float* const fields = reinterpret_cast<float*>(row);
                    fields[0] = kQueries[q];
                    fields[1] = kQueries[(q + 5) % kQueryCount];
                    fields[2] = kQueries[(q + 11) % kQueryCount];
                    void* const curve = g_flatCurve;
                    memcpy(row + 0x10, &curve, sizeof curve);
                    fields[5] = kQueries[q];
                    fields[7] = counters[c];

                    float* const ours = nfs::math::EvaluateAt_64c3e0(
                        indices[x], reinterpret_cast<float*>(g_out.Ours()));
                    float* const theirs = original(
                        indices[x], reinterpret_cast<float*>(g_out.Theirs()));

                    char name[64];
                    snprintf(name, sizeof name, "EvaluateAt[%u]", label++);
                    if (ours != reinterpret_cast<float*>(g_out.Ours()) ||
                        theirs != reinterpret_cast<float*>(g_out.Theirs())) {
                        printf("    %s: ответом должен быть приёмник\n", name);
                        ++bad;
                    }
                    bad += g_out.Compare(name);
                }
            }
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0064CAE0

int TotalLengthCase() {
    using Fn = float NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064cae0);

    const int counts[] = {0, 1, 2, 3, 5};
    const unsigned dirty[] = {0u, 1u, 0xffffffffu};

    int bad = 0;
    unsigned label = 0;
    for (unsigned d = 0; d < sizeof(dirty) / sizeof(dirty[0]); ++d) {
        for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
            for (unsigned q = 0; q < kQuietValueCount; ++q) {
                ResetAll();
                g_object.SeedWord(0x14, dirty[d]);
                g_object.SeedWord(0x04, static_cast<unsigned>(counts[c]));
                g_object.SeedPointer(0x0c, g_object, kArray);
                g_object.Seed(0x20, kQuietValues[q]);
                for (unsigned p = 0; p < 5; ++p) {
                    for (unsigned w = 0; w < 3; ++w) {
                        g_object.Seed(kArray + p * 0x10 + w * 4,
                                      kQuietValues[(q + p * 3 + w * 7) %
                                                   kQuietValueCount]);
                    }
                }

                const float ours = nfs::math::TotalLength_64cae0(g_object.Ours());
                const float theirs = original(g_object.Theirs());

                bad += CompareOne("TotalLength", label, ours, theirs);
                char name[64];
                snprintf(name, sizeof name, "TotalLength[%u]", label++);
                bad += g_object.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006495f0, "Clamp_6495f0", ClampCase);
NFS_DIFF_CASE(0x00649970, "NearestIndex_649970", NearestIndexCase);
NFS_DIFF_CASE(0x006499e0, "Init_6499e0", InitCase);
NFS_DIFF_CASE(0x0064bd80, "Slope_64bd80", SlopeCase);
NFS_DIFF_CASE(0x0064bdf0, "tEnvelope_GetValue", InterpolateCase);
NFS_DIFF_CASE(0x0064bfb0, "ScaledValue_64bfb0", ScaledValueCase);
NFS_DIFF_CASE(0x0064c1b0, "Value_64c1b0", ValueCase);
NFS_DIFF_CASE(0x0064c270, "tShaker_GetValue", EvaluateCase);
NFS_DIFF_CASE(0x0064c3e0, "EvaluateAt_64c3e0", EvaluateAtCase);
NFS_DIFF_CASE(0x0064cae0, "TotalLength_64cae0", TotalLengthCase);
