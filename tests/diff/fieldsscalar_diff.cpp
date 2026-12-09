#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/fields.cpp — шестидесяти скалярных подмен полосы:
// зажимы в диапазон, счётчики, кривые, публикация пары полей с флагом и
// десяток предикатов.
//
// Смысл разбора именно здесь виден лучше, чем где-либо ещё в стенде. Почти
// каждая из этих функций сводится к сравнению, а оригинал пишет сравнения
// через `fcom`/`fcomp` и маску над словом состояния, и маски эти расходятся
// на том, чего нет: у одной NaN уходит по истинной ветке, у другой по ложной.
// Прочесть это по дизассемблеру можно, но ошибиться — вдвое легче, и ошибка
// не видна ни одной механической проверке: операнд `ret` сходится, адреса
// сходятся, регистры сходятся. Поэтому каждый разбор ниже обязан прогнать
// через функцию хотя бы один NaN и обе бесконечности.
//
// Объекты заводятся парами, залитыми одинаково, и сравниваются ЦЕЛИКОМ, а не
// по тем полям, в которые мы думаем, что пишем: запись мимо поля — ровно тот
// дефект, который чтение пропускает.
//
// Указатель, который разбор кладёт в объект, у двух сторон разный по
// определению — он указывает на их собственные блоки. Поэтому перед сравнением
// такой слот сперва проверяется на то, что функция его не переписала, и лишь
// потом равняется.

namespace nfs::math {

float NFS_STDCALL ClampToUnit(float value);
float NFS_THISCALL ComplementOfField(const void* self);
float NFS_THISCALL ClampedField(const void* self);
float NFS_THISCALL SegmentParameter(const void* self, unsigned);
float NFS_THISCALL ClampedPackedFraction(const void* self);

template <unsigned Field>
void NFS_THISCALL AccumulateIntoUnit(void* self, float amount);
template <unsigned Field>
void NFS_THISCALL AccumulateAboveZero(void* self, float amount);
template <unsigned Field, unsigned Ceiling>
void NFS_THISCALL StoreClampedBelow(void* self, float value);
template <unsigned Lower, unsigned Upper, unsigned Destination>
void NFS_THISCALL StoreBetweenFields(void* self, float value);

float StepOfRevs(float value);
float CubicClamped(float x, const void* coefficients);
long double NFS_THISCALL CurveOrLine(const void* self, float x);
float BezierAt(float t, const void* control);
float ShapeUnit(float x, float parameter);
void NFS_THISCALL tCubic1D_ClampDerivative(void* self, float limit);

void NFS_THISCALL SpendCounter(void* self, float amount);
void NFS_THISCALL SpendCounterAtRate(void* self, float amount);
float NFS_THISCALL AverageAndClamp(void* self, float sample);
void NFS_THISCALL TrackSampleAndAverage(void* self, float sample);
void NFS_THISCALL AdvanceGuardedTimer(void* self);
void NFS_THISCALL AdvanceTableCursor(void* self, float step);
float NFS_THISCALL RangeOfIndex(const void* self, int index);
void NFS_THISCALL RaiseHold(void* self, float value);
float StepToward(float value, float target, float step);
float SmallerOfSameSign(float first, float second);

template <unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPair(void* self, float first, float second);
template <unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void* self, const float* source);
void NFS_STDCALL ClearPairWithFlags(void* record);
void NFS_THISCALL PublishFlagAsFraction(void* self, char flag);
void NFS_THISCALL StoreNonNegativeWhenChanged(void* self, float value);

void RunSettlingSpring(void* record);
void* NFS_THISCALL StoreInterval(void* self, float a, float b, float c, float d);
void NFS_THISCALL StoreRangeAndStart(void* self, float lower, float upper,
                                     float first, float start, float second);
void NFS_THISCALL ResetRunFields(void* self, unsigned);
void NFS_THISCALL ResetRateFields(void* self);

bool NFS_THISCALL FieldBelowKindMark(const void* self);
int StateOfBlock(const void* owner);
bool NFS_STDCALL WithinTolerance(float first, float second, float tolerance);
int DivisionIsFaulty();

void NFS_THISCALL RescaleByNewRate(void* self, float rate);
float NFS_THISCALL RateOfBlock(const void* self, unsigned index);
float NFS_THISCALL SteeringLimit(void* self, const void* other);
float NFS_THISCALL BackwardsDragRate(const void* self, unsigned index,
                                     float amount);
long double LerpBetweenOwnerEnds(const void* first, const void* second,
                                 const void* nudge);
bool NFS_THISCALL ReadPackedCount(const void* self, float* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareBool;
using ::nfs::diff::CompareInt;
using ::nfs::diff::CompareOne;
using ::nfs::diff::CompareWideOne;
using ::nfs::diff::Constant;
using ::nfs::diff::kInf;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::kNaN;
using ::nfs::diff::kNegInf;
using ::nfs::diff::kNegZero;
using ::nfs::diff::kSignallingNaN;
using ::nfs::diff::Twin;

// Объект под подмену и три блока, на которые он ссылается. Заведены статически:
// главный больше шести килобайт на сторону — `AdvanceGuardedTimer` пишет по
// +0x17c4, — и на стеке ему не место.
Twin<0x1800> g_object;
Twin<0x200> g_blockA;
Twin<0x200> g_blockB;
Twin<0x200> g_blockC;

void ResetAll() {
    g_object.Fill(0xcd);
    g_blockA.Fill(0xa5);
    g_blockB.Fill(0x5a);
    g_blockC.Fill(0x3c);
}


}  // namespace


// ================================================================ зажимы ====

namespace {

// ------------------------------------------------------- 0x006BF250

int ClampToUnitCase() {
    using Fn = float NFS_STDCALL(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006bf250);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        bad += CompareOne("ClampToUnit", i, nfs::math::ClampToUnit(kValues[i]),
                          original(kValues[i]));
    }
    return bad;
}

// Три функции одной формы, читающие своё из трёх разных мест. Поле заводится
// целиком по одному значению за раз, а не набором: цена прогона мала, а
// разбирать расхождение по одному входу проще.
int FieldClampCase(const char* what, unsigned address, unsigned field,
                   float NFS_THISCALL (*ours)(const void*)) {
    using Fn = float NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        g_object.Seed(field, kValues[i]);
        const float mine = ours(g_object.Ours());
        const float theirs = original(g_object.Theirs());
        bad += CompareOne(what, i, mine, theirs);
        bad += g_object.Compare(what);
    }
    return bad;
}

// ------------------------------------------------------- 0x006B8950

int ComplementOfFieldCase() {
    return FieldClampCase("ComplementOfField", 0x006b8950, 0x3c,
                          nfs::math::ComplementOfField);
}

// ------------------------------------------------------- 0x006B3CE0

int ClampedFieldCase() {
    return FieldClampCase("ClampedField", 0x006b3ce0, 0x20,
                          nfs::math::ClampedField);
}

// ------------------------------------------------------- 0x004B06D0

int SegmentParameterCase() {
    using Fn = float NFS_THISCALL(const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b06d0);

    // Три поля: числитель и оба конца отрезка. Совпадение концов даёт деление
    // на ноль, и обе стороны обязаны выйти из него одинаково.
    const float ends[][3] = {
        {0.5f, 0.0f, 1.0f},   {0.0f, 0.0f, 1.0f},  {1.0f, 0.0f, 1.0f},
        {2.0f, 0.0f, 1.0f},   {-1.0f, 0.0f, 1.0f}, {0.5f, 1.0f, 1.0f},
        {1.0f, 1.0f, 1.0f},   {0.5f, 1.0f, 0.0f},  {kNaN, 0.0f, 1.0f},
        {0.5f, kNaN, 1.0f},   {kInf, 0.0f, kInf},  {kNegInf, 0.0f, 1.0f},
        {0.5f, kNegInf, kInf},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(ends) / sizeof(ends[0]); ++i) {
        ResetAll();
        g_object.Seed(0x10, ends[i][0]);
        g_object.Seed(0x08, ends[i][1]);
        g_object.Seed(0x0c, ends[i][2]);
        const float mine = nfs::math::SegmentParameter(g_object.Ours(), 0);
        const float theirs = original(g_object.Theirs(), 0);
        bad += CompareOne("SegmentParameter", i, mine, theirs);
        bad += g_object.Compare("SegmentParameter");
    }
    return bad;
}

// ------------------------------------------------------- 0x005DB4D0

int ClampedPackedFractionCase() {
    using Fn = float NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005db4d0);

    // Упакованное слово, а не число: интересны оба края знакового короткого и
    // обе точки, где произведение выходит за единицу.
    const short packed[] = {0, 1, -1, 32767, -32768, 16384, -16384, 32000,
                            -32000, 100, -100};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(packed) / sizeof(packed[0]); ++i) {
        ResetAll();
        g_object.SeedShort(0x10, packed[i]);
        const float mine = nfs::math::ClampedPackedFraction(g_object.Ours());
        const float theirs = original(g_object.Theirs());
        bad += CompareOne("ClampedPackedFraction", i, mine, theirs);
        bad += g_object.Compare("ClampedPackedFraction");
    }
    return bad;
}

// Общая форма для «прибавить и зажать»: поле заводится каждым из значений и
// каждым из них же прибавляется.
int AccumulateCase(const char* what, unsigned address, unsigned field,
                   void NFS_THISCALL (*ours)(void*, float)) {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_object.Seed(field, kValues[i]);
            ours(g_object.Ours(), kValues[j]);
            original(g_object.Theirs(), kValues[j]);
            char name[64];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x006A11C0

int AccumulateIntoUnitFcCase() {
    return AccumulateCase("AccumulateIntoUnit<0xfc>", 0x006a11c0, 0xfc,
                          nfs::math::AccumulateIntoUnit<0xfcu>);
}

// ------------------------------------------------------- 0x006F8F60

int AccumulateIntoUnit38Case() {
    return AccumulateCase("AccumulateIntoUnit<0x38>", 0x006f8f60, 0x38,
                          nfs::math::AccumulateIntoUnit<0x38u>);
}

// ------------------------------------------------------- 0x005DC6D0

int AccumulateAboveZeroCase() {
    return AccumulateCase("AccumulateAboveZero<0x120>", 0x005dc6d0, 0x120,
                          nfs::math::AccumulateAboveZero<0x120u>);
}

// ------------------------------------------------------- 0x006AE110

int StoreClampedBelowCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006ae110);

    // Потолок здесь не единица, а слово образа, поэтому входы строятся от него
    // самого: разбор не должен знать, чему оно равно.
    const float ceiling = Constant(0x008aadec);
    const float around[] = {0.0f, kNegZero, ceiling, ceiling - 1.0f,
                            ceiling + 1.0f, -ceiling, kNaN, kInf, kNegInf,
                            ceiling * 0.5f};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(around) / sizeof(around[0]); ++i) {
        ResetAll();
        nfs::math::StoreClampedBelow<0x74u, 0x8aadecu>(g_object.Ours(),
                                                       around[i]);
        original(g_object.Theirs(), around[i]);
        char name[64];
        snprintf(name, sizeof name, "StoreClampedBelow[%u]", i);
        bad += g_object.Compare(name);
    }
    return bad;
}

// Значение, удержанное между двумя полями объекта и записанное в третье.
int BetweenFieldsCase(const char* what, unsigned address, unsigned lower,
                      unsigned upper,
                      void NFS_THISCALL (*ours)(void*, float)) {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 3) {
            ResetAll();
            g_object.Seed(lower, kValues[j]);
            g_object.Seed(upper, kValues[(j + 4) % kValueCount]);
            ours(g_object.Ours(), kValues[i]);
            original(g_object.Theirs(), kValues[i]);
            char name[64];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0050DF10

int StoreBetweenFields20Case() {
    return BetweenFieldsCase("StoreBetweenFields<0x20,0x1c,0x40>", 0x0050df10,
                             0x20, 0x1c,
                             nfs::math::StoreBetweenFields<0x20u, 0x1cu, 0x40u>);
}

// ------------------------------------------------------- 0x007A5A20

int StoreBetweenFields04Case() {
    return BetweenFieldsCase("StoreBetweenFields<0x4,0x8,0xc>", 0x007a5a20, 0x04,
                             0x08,
                             nfs::math::StoreBetweenFields<0x4u, 0x8u, 0xcu>);
}

// ------------------------------------------------------- 0x007AA2A0

int StoreBetweenFields14Case() {
    return BetweenFieldsCase("StoreBetweenFields<0x14,0x18,0x1c>", 0x007aa2a0,
                             0x14, 0x18,
                             nfs::math::StoreBetweenFields<0x14u, 0x18u, 0x1cu>);
}

// ------------------------------------------------------- 0x00569730

int StepOfRevsCase() {
    using Fn = float(float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00569730);

    // Четыре ступени — четыре слова образа; интересны они сами и точки вокруг.
    const float steps[] = {Constant(0x00899100), Constant(0x008a05c4),
                           Constant(0x00897674), Constant(0x00896d28)};
    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < 4; ++i) {
        const float around[] = {steps[i] - 1.0f, steps[i], steps[i] + 1.0f};
        for (unsigned j = 0; j < 3; ++j) {
            bad += CompareOne("StepOfRevs", label++,
                              nfs::math::StepOfRevs(around[j]),
                              original(around[j]));
        }
    }
    for (unsigned i = 0; i < kValueCount; ++i) {
        bad += CompareOne("StepOfRevs", label++,
                          nfs::math::StepOfRevs(kValues[i]),
                          original(kValues[i]));
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006bf250, "ClampToUnit", ClampToUnitCase);
NFS_DIFF_CASE(0x006b8950, "ComplementOfField", ComplementOfFieldCase);
NFS_DIFF_CASE(0x006b3ce0, "ClampedField", ClampedFieldCase);
NFS_DIFF_CASE(0x004b06d0, "SegmentParameter", SegmentParameterCase);
NFS_DIFF_CASE(0x005db4d0, "ClampedPackedFraction", ClampedPackedFractionCase);
NFS_DIFF_CASE(0x006a11c0, "AccumulateIntoUnit<0xfc>", AccumulateIntoUnitFcCase);
NFS_DIFF_CASE(0x006f8f60, "AccumulateIntoUnit<0x38>", AccumulateIntoUnit38Case);
NFS_DIFF_CASE(0x005dc6d0, "AccumulateAboveZero", AccumulateAboveZeroCase);
NFS_DIFF_CASE(0x006ae110, "StoreClampedBelow", StoreClampedBelowCase);
NFS_DIFF_CASE(0x0050df10, "StoreBetweenFields<0x20>", StoreBetweenFields20Case);
NFS_DIFF_CASE(0x007a5a20, "StoreBetweenFields<0x4>", StoreBetweenFields04Case);
NFS_DIFF_CASE(0x007aa2a0, "StoreBetweenFields<0x14>", StoreBetweenFields14Case);
NFS_DIFF_CASE(0x00569730, "StepOfRevs", StepOfRevsCase);

// ================================================================ кривые ====

namespace {

// ------------------------------------------------------- 0x00768980

int CubicClampedCase() {
    using Fn = float(float, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00768980);

    // Коэффициенты лежат задом наперёд: +0x0c старший. Наборы подобраны так,
    // чтобы ответ попадал под потолок, под пол и между ними, а последний даёт
    // NaN изнутри многочлена, а не с входа.
    const float sets[][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f},   {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},   {0.5f, -1.0f, 2.0f, -1.0f},
        {0.0f, 0.0f, 0.0f, 1e30f},  {0.0f, 0.0f, 0.0f, -1e30f},
        {kInf, 0.0f, 0.0f, kNegInf},
    };

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < sizeof(sets) / sizeof(sets[0]); ++i) {
        ResetAll();
        for (unsigned k = 0; k < 4; ++k) { g_blockA.Seed(k * 4, sets[i][k]); }
        for (unsigned j = 0; j < kValueCount; ++j) {
            const float mine = nfs::math::CubicClamped(kValues[j],
                                                       g_blockA.Ours());
            const float theirs = original(kValues[j], g_blockA.Theirs());
            bad += CompareOne("CubicClamped", label++, mine, theirs);
        }
        bad += g_blockA.Compare("CubicClamped(коэффициенты)");
    }
    return bad;
}

// ------------------------------------------------------- 0x0046DE90

int CurveOrLineCase() {
    using Fn = decltype(nfs::math::CurveOrLine);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046de90);

    // Три состояния байта, который решает, кривая это или прямая: указателя
    // нет вовсе, байт ноль, байт не ноль. Пустой указатель здесь не край, а
    // рабочая ветка.
    int bad = 0;
    unsigned label = 0;
    for (unsigned state = 0; state < 3; ++state) {
        ResetAll();
        g_blockA.Seed(0x00, 2.0f);
        g_blockA.Seed(0x08, -3.0f);
        g_blockA.Seed(0x10, 0.5f);
        g_blockA.Seed(0x14, -1.5f);
        g_blockA.Seed(0x18, 4.0f);
        g_blockA.Seed(0x1c, -0.25f);
        g_object.SeedPointer(0x8c, g_blockA);
        if (state == 0) {
            g_object.SeedNull(0xc4);
        } else {
            g_blockB.SeedByte(0x02, state == 1 ? 0 : 1);
            g_object.SeedPointer(0xc4, g_blockB);
        }

        for (unsigned j = 0; j < kValueCount; ++j) {
            const long double mine = nfs::math::CurveOrLine(g_object.Ours(),
                                                      kValues[j]);
            const long double theirs = original(g_object.Theirs(), kValues[j]);
            bad += CompareWideOne("CurveOrLine", label++, mine, theirs);
        }
        bad += g_object.Compare("CurveOrLine(объект)");
        bad += g_blockA.Compare("CurveOrLine(коэффициенты)");
        if (state != 0) { bad += g_blockB.Compare("CurveOrLine(флаги)"); }
    }
    return bad;
}

// ------------------------------------------------------- 0x0073DAB0

int BezierAtCase() {
    using Fn = float(float, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073dab0);

    const float points[][4] = {
        {0.0f, 0.0f, 1.0f, 1.0f},   {0.0f, 1.0f, 0.0f, 1.0f},
        {1.0f, -1.0f, 1.0f, -1.0f}, {0.0f, 0.0f, 0.0f, 0.0f},
        {kInf, 0.0f, 0.0f, kNegInf},
    };

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
        ResetAll();
        g_blockA.Seed(0x04, points[i][0]);
        g_blockA.Seed(0x14, points[i][1]);
        g_blockA.Seed(0x24, points[i][2]);
        g_blockA.Seed(0x34, points[i][3]);
        for (unsigned j = 0; j < kValueCount; ++j) {
            const float mine = nfs::math::BezierAt(kValues[j], g_blockA.Ours());
            const float theirs = original(kValues[j], g_blockA.Theirs());
            bad += CompareOne("BezierAt", label++, mine, theirs);
        }
        bad += g_blockA.Compare("BezierAt(точки)");
    }
    return bad;
}

// ------------------------------------------------------- 0x006C3500

int ShapeUnitCase() {
    using Fn = float(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006c3500);

    // Параметр стои́т в знаменателе, поэтому ноль и оба знака нуля здесь —
    // рабочие входы, а не край.
    const float parameters[] = {1.0f, 0.5f, 2.0f, 0.0f, kNegZero, -1.0f,
                                kInf, kNaN, 1e-30f};
    int bad = 0;
    unsigned label = 0;
    for (unsigned p = 0; p < sizeof(parameters) / sizeof(parameters[0]); ++p) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            const float mine = nfs::math::ShapeUnit(kValues[j], parameters[p]);
            const float theirs = original(kValues[j], parameters[p]);
            bad += CompareOne("ShapeUnit", label++, mine, theirs);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x006512A0

int LimitCubicSlopeCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006512a0);

    // Обратная величина берётся один раз и умножается обратно, поэтому ответ
    // не равен тому, что дало бы деление дважды: разбор обязан пройти и через
    // ноль в знаменателе, где обе стороны получают бесконечность.
    const float ends[] = {1.0f, 2.0f, 0.5f, 0.0f, kNegZero, -1.0f, kInf, kNaN};
    const float limits[] = {0.0f, 1.0f, 1e30f, kInf, kNaN, -1.0f};

    int bad = 0;
    unsigned label = 0;
    for (unsigned e = 0; e < sizeof(ends) / sizeof(ends[0]); ++e) {
        for (unsigned l = 0; l < sizeof(limits) / sizeof(limits[0]); ++l) {
            ResetAll();
            g_object.Seed(0x24, ends[e]);
            g_object.Seed(0x10, 0.5f);
            g_object.Seed(0x14, -1.25f);
            g_object.Seed(0x18, 3.0f);
            g_object.Seed(0x0c, 7.0f);
            nfs::math::tCubic1D_ClampDerivative(g_object.Ours(), limits[l]);
            original(g_object.Theirs(), limits[l]);
            char name[64];
            snprintf(name, sizeof name, "tCubic1D_ClampDerivative[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00768980, "CubicClamped", CubicClampedCase);
NFS_DIFF_CASE(0x0046de90, "CurveOrLine", CurveOrLineCase);
NFS_DIFF_CASE(0x0073dab0, "BezierAt", BezierAtCase);
NFS_DIFF_CASE(0x006c3500, "ShapeUnit", ShapeUnitCase);
NFS_DIFF_CASE(0x006512a0, "tCubic1D_ClampDerivative", LimitCubicSlopeCase);

// ============================================================== счётчики ====

namespace {

// ------------------------------------------------------- 0x0066A460

int SpendCounterCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0066a460);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            g_object.Seed(0xb0, kValues[i]);
            nfs::math::SpendCounter(g_object.Ours(), kValues[j]);
            original(g_object.Theirs(), kValues[j]);
            char name[64];
            snprintf(name, sizeof name, "SpendCounter[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// Счётчик, списываемый по ставке владельца. Две копии по разным адресам;
// владелец лежит за указателем, и его поле — делитель, поэтому ноль там
// рабочий вход, а не край.
int SpendCounterAtRateCase(const char* what, unsigned address) {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned r = 0; r < kValueCount; r += 2) {
            ResetAll();
            g_object.Seed(0x68, kValues[i]);
            g_blockA.Seed(0x50, kValues[r]);
            g_object.SeedPointer(0x78, g_blockA);
            nfs::math::SpendCounterAtRate(g_object.Ours(), 3.0f);
            original(g_object.Theirs(), 3.0f);
            char name[64];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

int SpendCounterAtRateCbCase() {
    return SpendCounterAtRateCase("SpendCounterAtRate<cb50>", 0x0068cb50);
}

int SpendCounterAtRateDbCase() {
    return SpendCounterAtRateCase("SpendCounterAtRate<db0>", 0x0068cdb0);
}

// ------------------------------------------------------- 0x00700DB0

int AverageAndClampCase() {
    using Fn = float NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00700db0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_object.Seed(0x28, kValues[i]);
            const float mine = nfs::math::AverageAndClamp(g_object.Ours(),
                                                          kValues[j]);
            const float theirs = original(g_object.Theirs(), kValues[j]);
            bad += CompareOne("AverageAndClamp", label, mine, theirs);
            char name[64];
            snprintf(name, sizeof name, "AverageAndClamp[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x004B34D0

int TrackSampleAndAverageCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b34d0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_object.Seed(0x118, kValues[i]);
            g_object.Seed(0x120, kValues[(i + 3) % kValueCount]);
            nfs::math::TrackSampleAndAverage(g_object.Ours(), kValues[j]);
            original(g_object.Theirs(), kValues[j]);
            char name[64];
            snprintf(name, sizeof name, "TrackSampleAndAverage[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x007375C0

int AdvanceGuardedTimerCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007375c0);

    // Шаг берётся из глобали, которую разбор не трогает: она у обеих сторон
    // одна и та же. Обе ветки достаются полем — сумма проходит и не проходит
    // отметку в зависимости от того, что в нём лежит.
    const float held[] = {0.0f, kNegZero, Constant(0x008b2e60),
                          Constant(0x008b2e60) + 0.01f,
                          Constant(0x008b2e60) - 0.01f, 1.0f, -1.0f,
                          kInf, kNegInf, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned guard = 0; guard < 2; ++guard) {
        for (unsigned i = 0; i < sizeof(held) / sizeof(held[0]); ++i) {
            ResetAll();
            g_object.SeedByte(0x17c0, static_cast<unsigned char>(guard));
            g_object.Seed(0x17c4, held[i]);
            nfs::math::AdvanceGuardedTimer(g_object.Ours());
            original(g_object.Theirs());
            char name[64];
            snprintf(name, sizeof name, "AdvanceGuardedTimer[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0064C220

int AdvanceTableCursorCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0064c220);

    // Курсор роняется записью нуля в тот самый слот, из которого взят
    // владелец, поэтому слот сверяется отдельно: расхождением считается не
    // сама запись, а несогласие сторон о ней.
    const float steps[] = {0.0f, 1.0f, -1.0f, 100.0f, -100.0f, kInf, kNaN};
    const float positions[] = {0.0f, 5.0f, 25.0f, -5.0f, kNaN};

    int bad = 0;
    unsigned label = 0;
    for (unsigned owned = 0; owned < 2; ++owned) {
        for (unsigned s = 0; s < sizeof(steps) / sizeof(steps[0]); ++s) {
            for (unsigned p = 0; p < sizeof(positions) / sizeof(positions[0]);
                 ++p) {
                ResetAll();
                // Таблица пар: ключи 0, 10, 20, 30 через восемь байт.
                for (unsigned k = 0; k < 4; ++k) {
                    g_blockB.Seed(k * 8, static_cast<float>(k) * 10.0f);
                    g_blockB.Seed(k * 8 + 4, 1.0f);
                }
                g_blockA.SeedPointer(0x00, g_blockB);
                g_blockA.SeedWord(0x04, 4);
                g_object.Seed(0x14, positions[p]);
                g_object.Seed(0x18, 2.0f);
                if (owned == 0) {
                    g_object.SeedNull(0x10);
                } else {
                    g_object.SeedPointer(0x10, g_blockA);
                }

                nfs::math::AdvanceTableCursor(g_object.Ours(), steps[s]);
                original(g_object.Theirs(), steps[s]);

                char name[64];
                snprintf(name, sizeof name, "AdvanceTableCursor[%u]", label++);
                bad += g_object.Compare(name);
                bad += g_blockA.Compare(name);
                bad += g_blockB.Compare(name);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0078A750

int RangeOfIndexCase() {
    using Fn = float NFS_THISCALL(const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0078a750);

    // Индекс читается как беззнаковый прибавлением двойки в тридцать второй,
    // поэтому отрицательные здесь — рабочая ветка, а не край.
    const int indices[] = {0, 1, 7, -1, -2, 0x7fffffff,
                           static_cast<int>(0x80000000u), -1000000};
    const float ranges[][3] = {
        {0.0f, 1.0f, 0.5f},   {1.0f, 0.0f, 0.5f},  {0.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, 1e-8f}, {0.0f, 1.0f, kInf},  {0.0f, kNaN, 1.0f},
    };

    int bad = 0;
    unsigned label = 0;
    for (unsigned r = 0; r < sizeof(ranges) / sizeof(ranges[0]); ++r) {
        for (unsigned i = 0; i < sizeof(indices) / sizeof(indices[0]); ++i) {
            ResetAll();
            g_object.Seed(0x130, ranges[r][0]);
            g_object.Seed(0x134, ranges[r][1]);
            g_object.Seed(0x13c, ranges[r][2]);
            const float mine = nfs::math::RangeOfIndex(g_object.Ours(),
                                                       indices[i]);
            const float theirs = original(g_object.Theirs(), indices[i]);
            bad += CompareOne("RangeOfIndex", label++, mine, theirs);
            bad += g_object.Compare("RangeOfIndex");
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0068CC10

int RaiseHoldCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068cc10);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned h = 0; h < kValueCount; h += 2) {
            ResetAll();
            g_blockA.Seed(0x50, kValues[h]);
            g_object.SeedPointer(0x2c, g_blockA);
            g_object.Seed(0x1c, kValues[(h + 5) % kValueCount]);
            nfs::math::RaiseHold(g_object.Ours(), kValues[i]);
            original(g_object.Theirs(), kValues[i]);
            char name[64];
            snprintf(name, sizeof name, "RaiseHold[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x006E8EF0

int StepTowardCase() {
    using Fn = float(float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006e8ef0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned v = 0; v < kValueCount; ++v) {
        for (unsigned t = 0; t < kValueCount; ++t) {
            for (unsigned s = 0; s < kValueCount; s += 4) {
                const float mine = nfs::math::StepToward(kValues[v], kValues[t],
                                                         kValues[s]);
                const float theirs = original(kValues[v], kValues[t],
                                              kValues[s]);
                bad += CompareOne("StepToward", label++, mine, theirs);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x00695870

int SmallerOfSameSignCase() {
    using Fn = float(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00695870);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kValueCount; ++a) {
        for (unsigned b = 0; b < kValueCount; ++b) {
            const float mine = nfs::math::SmallerOfSameSign(kValues[a],
                                                            kValues[b]);
            const float theirs = original(kValues[a], kValues[b]);
            bad += CompareOne("SmallerOfSameSign", label++, mine, theirs);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0066a460, "SpendCounter", SpendCounterCase);
NFS_DIFF_CASE(0x0068cb50, "SpendCounterAtRate<cb50>", SpendCounterAtRateCbCase);
NFS_DIFF_CASE(0x0068cdb0, "SpendCounterAtRate<cdb0>", SpendCounterAtRateDbCase);
NFS_DIFF_CASE(0x00700db0, "AverageAndClamp", AverageAndClampCase);
NFS_DIFF_CASE(0x004b34d0, "TrackSampleAndAverage", TrackSampleAndAverageCase);
NFS_DIFF_CASE(0x007375c0, "AdvanceGuardedTimer", AdvanceGuardedTimerCase);
NFS_DIFF_CASE(0x0064c220, "AdvanceTableCursor", AdvanceTableCursorCase);
NFS_DIFF_CASE(0x0078a750, "RangeOfIndex", RangeOfIndexCase);
NFS_DIFF_CASE(0x0068cc10, "RaiseHold", RaiseHoldCase);
NFS_DIFF_CASE(0x006e8ef0, "StepToward", StepTowardCase);
NFS_DIFF_CASE(0x00695870, "SmallerOfSameSign", SmallerOfSameSignCase);

// ================================================================= флаги ====

namespace {

// Пара полей, публикуемая с флагом изменения. Три раскладки и два способа
// передать значения: врозь словами и указателем через стек сопроцессора. На
// сигнальном NaN эти два не одно и то же, поэтому оба прогоняются всем
// набором, а не только обычными числами.
int PublishPairCase(const char* what, unsigned address, unsigned refA,
                    unsigned refB,
                    void NFS_THISCALL (*ours)(void*, float, float)) {
    using Fn = void NFS_THISCALL(void*, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_object.Seed(refA, kValues[j]);
            g_object.Seed(refB, kValues[(j + 3) % kValueCount]);
            g_object.SeedShort(0x28, 0);
            g_object.SeedShort(0x54, 0);
            ours(g_object.Ours(), kValues[i], kValues[(i + 1) % kValueCount]);
            original(g_object.Theirs(), kValues[i],
                     kValues[(i + 1) % kValueCount]);
            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

int PublishPairFromCase(const char* what, unsigned address, unsigned refA,
                        unsigned refB,
                        void NFS_THISCALL (*ours)(void*, const float*)) {
    using Fn = void NFS_THISCALL(void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_object.Seed(refA, kValues[j]);
            g_object.Seed(refB, kValues[(j + 3) % kValueCount]);
            g_object.SeedShort(0x28, 0);
            g_object.SeedShort(0x54, 0);
            float source[2] = {kValues[i], kValues[(i + 1) % kValueCount]};
            ours(g_object.Ours(), source);
            original(g_object.Theirs(), source);
            char name[80];
            snprintf(name, sizeof name, "%s[%u]", what, label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

int PublishPair46a240Case() {
    return PublishPairCase("PublishPair<4,c,30,38>@46a240", 0x0046a240, 0x0c,
                           0x38, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
}
int PublishPair649b00Case() {
    return PublishPairCase("PublishPair<4,c,30,38>@649b00", 0x00649b00, 0x0c,
                           0x38, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
}
int PublishPair46a200Case() {
    return PublishPairCase("PublishPair<0,8,2c,34>@46a200", 0x0046a200, 0x08,
                           0x34, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
}
int PublishPair50dd40Case() {
    return PublishPairCase("PublishPair<0,8,2c,34>@50dd40", 0x0050dd40, 0x08,
                           0x34, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
}
int PublishPair46a280Case() {
    return PublishPairCase("PublishPair<8,0,34,2c>@46a280", 0x0046a280, 0x00,
                           0x2c, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
}
int PublishPair649b40Case() {
    return PublishPairCase("PublishPair<8,0,34,2c>@649b40", 0x00649b40, 0x00,
                           0x2c, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
}

int PublishPairFrom46bf10Case() {
    return PublishPairFromCase("PublishPairFrom<4,c,30,38>@46bf10", 0x0046bf10,
                               0x0c, 0x38,
                               nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
}
int PublishPairFrom651510Case() {
    return PublishPairFromCase("PublishPairFrom<4,c,30,38>@651510", 0x00651510,
                               0x0c, 0x38,
                               nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
}
int PublishPairFrom46bed0Case() {
    return PublishPairFromCase("PublishPairFrom<0,8,2c,34>@46bed0", 0x0046bed0,
                               0x08, 0x34,
                               nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
}
int PublishPairFrom6514d0Case() {
    return PublishPairFromCase("PublishPairFrom<0,8,2c,34>@6514d0", 0x006514d0,
                               0x08, 0x34,
                               nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
}
int PublishPairFrom46bf50Case() {
    return PublishPairFromCase("PublishPairFrom<8,0,34,2c>@46bf50", 0x0046bf50,
                               0x00, 0x2c,
                               nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
}
int PublishPairFrom651550Case() {
    return PublishPairFromCase("PublishPairFrom<8,0,34,2c>@651550", 0x00651550,
                               0x00, 0x2c,
                               nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
}

// ------------------------------------------------------- 0x0046DC50

int ClearPairWithFlagsCase() {
    using Fn = void NFS_STDCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0046dc50);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            g_object.Seed(0x08, kValues[i]);
            g_object.Seed(0x0c, kValues[j]);
            g_object.SeedShort(0x28, 0);
            nfs::math::ClearPairWithFlags(g_object.Ours());
            original(g_object.Theirs());
            char name[64];
            snprintf(name, sizeof name, "ClearPairWithFlags[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0073DF50

int PublishFlagAsFractionCase() {
    using Fn = void NFS_THISCALL(void*, char);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073df50);

    int bad = 0;
    unsigned label = 0;
    for (unsigned flag = 0; flag < 3; ++flag) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_blockA.Seed(0x0c, kValues[i]);
            g_blockA.SeedWord(0x04, 0x11223344u);
            g_blockA.SeedWord(0x08, 0x55667788u);
            g_object.SeedPointer(0x1d4, g_blockA);
            const char values[] = {0, 1, -1};
            nfs::math::PublishFlagAsFraction(g_object.Ours(), values[flag]);
            original(g_object.Theirs(), values[flag]);
            char name[64];
            snprintf(name, sizeof name, "PublishFlagAsFraction[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x00568CF0

int StoreNonNegativeWhenChangedCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x00568cf0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            g_object.Seed(0x1c, kValues[i]);
            nfs::math::StoreNonNegativeWhenChanged(g_object.Ours(), kValues[j]);
            original(g_object.Theirs(), kValues[j]);
            char name[64];
            snprintf(name, sizeof name, "StoreNonNegativeWhenChanged[%u]",
                     label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0046a240, "PublishPair@46a240", PublishPair46a240Case);
NFS_DIFF_CASE(0x00649b00, "PublishPair@649b00", PublishPair649b00Case);
NFS_DIFF_CASE(0x0046a200, "PublishPair@46a200", PublishPair46a200Case);
NFS_DIFF_CASE(0x0050dd40, "PublishPair@50dd40", PublishPair50dd40Case);
NFS_DIFF_CASE(0x0046a280, "PublishPair@46a280", PublishPair46a280Case);
NFS_DIFF_CASE(0x00649b40, "PublishPair@649b40", PublishPair649b40Case);
NFS_DIFF_CASE(0x0046bf10, "PublishPairFrom@46bf10", PublishPairFrom46bf10Case);
NFS_DIFF_CASE(0x00651510, "PublishPairFrom@651510", PublishPairFrom651510Case);
NFS_DIFF_CASE(0x0046bed0, "PublishPairFrom@46bed0", PublishPairFrom46bed0Case);
NFS_DIFF_CASE(0x006514d0, "PublishPairFrom@6514d0", PublishPairFrom6514d0Case);
NFS_DIFF_CASE(0x0046bf50, "PublishPairFrom@46bf50", PublishPairFrom46bf50Case);
NFS_DIFF_CASE(0x00651550, "PublishPairFrom@651550", PublishPairFrom651550Case);
NFS_DIFF_CASE(0x0046dc50, "ClearPairWithFlags", ClearPairWithFlagsCase);
NFS_DIFF_CASE(0x0073df50, "PublishFlagAsFraction", PublishFlagAsFractionCase);
NFS_DIFF_CASE(0x00568cf0, "StoreNonNegativeWhenChanged",
              StoreNonNegativeWhenChangedCase);

// ============================================== состояния, ставки, ответы ====

namespace {



// ------------------------------------------------------- 0x00651B50

int RunSettlingSpringCase() {
    using Fn = void(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00651b50);

    // Слово состояния идёт два, один, ноль; четвёртое значение — чужое, и оба
    // обязаны выйти из него одинаково.
    const short states[] = {0, 1, 2, 3, -1};

    int bad = 0;
    unsigned label = 0;
    for (unsigned s = 0; s < sizeof(states) / sizeof(states[0]); ++s) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_object.SeedShort(0x28, states[s]);
            g_object.Seed(0x00, kValues[i]);
            g_object.Seed(0x04, kValues[(i + 2) % kValueCount]);
            g_object.Seed(0x08, kValues[(i + 5) % kValueCount]);
            g_object.Seed(0x20, 3.0f);
            g_object.Seed(0x24, 0.5f);
            nfs::math::RunSettlingSpring(g_object.Ours());
            original(g_object.Theirs());
            char name[64];
            snprintf(name, sizeof name, "RunSettlingSpring[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x004BA510, 0x004B0680

// Две копии одного тела. Первая отдаёт объект (`mov eax,ecx` на 0x004BA55D),
// вторая нет: в eax у неё остаётся первое из значений, загруженное для записи
// в +0x14. Наша подмена отдаёт объект в обоих случаях, и это не расхождение
// ровно потому, что eax второй никто не читает, — за это отвечает `make
// retval`, а здесь сравнивается только объект.
int StoreIntervalCase(const char* what, unsigned address, bool checkAnswer) {
    using Fn = void* NFS_THISCALL(void*, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        const float a = kValues[i];
        const float b = kValues[(i + 1) % kValueCount];
        const float c = kValues[(i + 2) % kValueCount];
        const float d = kValues[(i + 3) % kValueCount];
        void* const mine = nfs::math::StoreInterval(g_object.Ours(), a, b, c, d);
        void* const theirs = original(g_object.Theirs(), a, b, c, d);
        if (checkAnswer &&
            (mine != g_object.Ours() || theirs != g_object.Theirs())) {
            printf("    %s[%u]: ответ не объект\n", what, label);
            ++bad;
        }
        char name[64];
        snprintf(name, sizeof name, "%s[%u]", what, label++);
        bad += g_object.Compare(name);
    }
    // Ещё раз, но с концами, сходящимися вплотную: их раздвигает отдельная
    // ветка, и без такого набора она не исполняется вовсе.
    const float epsilon = Constant(0x00896abc);
    const float closes[][2] = {{1.0f, 1.0f},
                               {1.0f, 1.0f + epsilon},
                               {1.0f, 1.0f - epsilon},
                               {0.0f, kNegZero},
                               {kInf, kInf},
                               {kNaN, kNaN}};
    for (unsigned i = 0; i < sizeof(closes) / sizeof(closes[0]); ++i) {
        ResetAll();
        nfs::math::StoreInterval(g_object.Ours(), 2.0f, 3.0f, closes[i][0],
                                 closes[i][1]);
        original(g_object.Theirs(), 2.0f, 3.0f, closes[i][0], closes[i][1]);
        char name[64];
        snprintf(name, sizeof name, "%s[близко:%u]", what, i);
        bad += g_object.Compare(name);
    }
    return bad;
}

int StoreInterval4ba510Case() {
    return StoreIntervalCase("StoreInterval@4ba510", 0x004ba510, true);
}
int StoreInterval4b0680Case() {
    return StoreIntervalCase("StoreInterval@4b0680", 0x004b0680, false);
}

// ------------------------------------------------------- 0x0056CB20

int StoreRangeAndStartCase() {
    using Fn = void NFS_THISCALL(void*, float, float, float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0056cb20);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            nfs::math::StoreRangeAndStart(g_object.Ours(), kValues[i],
                                          kValues[(i + 4) % kValueCount],
                                          -7.0f, kValues[j], 9.0f);
            original(g_object.Theirs(), kValues[i],
                     kValues[(i + 4) % kValueCount], -7.0f, kValues[j], 9.0f);
            char name[64];
            snprintf(name, sizeof name, "StoreRangeAndStart[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x00690660

int ResetRunFieldsCase() {
    using Fn = void NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00690660);

    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; ++j) {
            ResetAll();
            g_object.Seed(0xcc, kValues[i]);
            g_object.Seed(0xc8, kValues[j]);
            g_object.SeedWord(0xd0, 0x0badf00du);
            nfs::math::ResetRunFields(g_object.Ours(), 0);
            original(g_object.Theirs(), 0);
            char name[64];
            snprintf(name, sizeof name, "ResetRunFields[%u]", label++);
            bad += g_object.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x006931E0

int ResetRateFieldsCase() {
    using Fn = void NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006931e0);

    int bad = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        ResetAll();
        g_blockA.Seed(0x5c, kValues[i]);
        g_object.SeedPointer(0x80, g_blockA);
        nfs::math::ResetRateFields(g_object.Ours());
        original(g_object.Theirs());
        char name[64];
        snprintf(name, sizeof name, "ResetRateFields[%u]", i);
        bad += g_object.Compare(name);
        bad += g_blockA.Compare(name);
    }
    return bad;
}

// ------------------------------------------------------- 0x00626EC0

int FieldBelowKindMarkCase() {
    using Fn = bool NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00626ec0);

    const int kinds[] = {0, 1, 2, 3, -1};
    int bad = 0;
    unsigned label = 0;
    for (unsigned k = 0; k < sizeof(kinds) / sizeof(kinds[0]); ++k) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_blockA.Seed(0x00, kValues[i]);
            g_object.SeedWord(0x00, static_cast<unsigned>(kinds[k]));
            g_object.SeedPointer(0x0c, g_blockA);
            const bool mine = nfs::math::FieldBelowKindMark(g_object.Ours());
            const bool theirs = original(g_object.Theirs());
            bad += CompareBool("FieldBelowKindMark", label++, mine, theirs);
            bad += g_object.Compare("FieldBelowKindMark(объект)");
            bad += g_blockA.Compare("FieldBelowKindMark(поле)");
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0066BB30

int StateOfBlockCase() {
    using Fn = int(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0066bb30);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kValueCount; ++a) {
        for (unsigned b = 0; b < kValueCount; b += 2) {
            ResetAll();
            g_blockA.Seed(0x18, kValues[a]);
            g_blockA.Seed(0x00, kValues[b]);
            g_blockA.Seed(0x0c, kValues[(a + b) % kValueCount]);
            g_object.SeedPointer(0x08, g_blockA);
            const int mine = nfs::math::StateOfBlock(g_object.Ours());
            const int theirs = original(g_object.Theirs());
            bad += CompareInt("StateOfBlock", label++, mine, theirs);
            bad += g_object.Compare("StateOfBlock(объект)");
            bad += g_blockA.Compare("StateOfBlock(блок)");
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x005D8BC0

int WithinToleranceCase() {
    using Fn = bool NFS_STDCALL(float, float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x005d8bc0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned a = 0; a < kValueCount; ++a) {
        for (unsigned b = 0; b < kValueCount; ++b) {
            for (unsigned t = 0; t < kValueCount; t += 5) {
                const bool mine = nfs::math::WithinTolerance(kValues[a],
                                                             kValues[b],
                                                             kValues[t]);
                const bool theirs = original(kValues[a], kValues[b],
                                             kValues[t]);
                bad += CompareBool("WithinTolerance", label++, mine, theirs);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x007CD9C0

int DivisionIsFaultyCase() {
    using Fn = int();
    Fn* const original = nfs::OriginalAt<Fn>(0x007cd9c0);
    return CompareInt("DivisionIsFaulty", 0, nfs::math::DivisionIsFaulty(),
                      original());
}

// ------------------------------------------------------- 0x006970C0

int RescaleByNewRateCase() {
    using Fn = void NFS_THISCALL(void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x006970c0);

    // Владелец лежит за двумя разыменованиями: в +0x30 адрес слота, в слоте
    // сам владелец. Ставка в +0x2c у него — делитель, и её ноль здесь рабочий.
    int bad = 0;
    unsigned label = 0;
    for (unsigned i = 0; i < kValueCount; ++i) {
        for (unsigned j = 0; j < kValueCount; j += 2) {
            ResetAll();
            g_blockB.Seed(0x2c, kValues[j]);
            g_blockB.Seed(0x3c, 11.0f);
            g_blockB.Seed(0x40, 2.0f);
            g_blockB.Seed(0x44, -3.0f);
            g_blockB.Seed(0x48, 0.25f);
            g_blockA.SeedPointer(0x00, g_blockB);
            g_object.SeedPointer(0x30, g_blockA);
            nfs::math::RescaleByNewRate(g_object.Ours(), kValues[i]);
            original(g_object.Theirs(), kValues[i]);
            char name[64];
            snprintf(name, sizeof name, "RescaleByNewRate[%u]", label++);
            bad += g_object.Compare(name);
            bad += g_blockA.Compare(name);
            bad += g_blockB.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0068E570

int RateOfBlockCase() {
    using Fn = float NFS_THISCALL(const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068e570);

    int bad = 0;
    unsigned label = 0;
    for (unsigned stopped = 0; stopped < 2; ++stopped) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned index = 0; index < 3; ++index) {
                ResetAll();
                g_blockA.SeedByte(0x134,
                                  static_cast<unsigned char>(stopped ? 1 : 0));
                g_blockA.Seed(0x78, kValues[i]);
                g_blockA.Seed(0xd0, 3.5f);
                g_blockA.Seed(0x110, kValues[(i + 4) % kValueCount]);
                g_blockA.Seed(0xfc, 6.0f);
                g_blockA.Seed(0xc4, kValues[(i + 2) % kValueCount]);
                g_object.SeedPointer(index * 4 + 0x168, g_blockA);
                const float mine = nfs::math::RateOfBlock(g_object.Ours(),
                                                          index);
                const float theirs = original(g_object.Theirs(), index);
                bad += CompareOne("RateOfBlock", label++, mine, theirs);
                bad += g_object.Compare("RateOfBlock(объект)");
                bad += g_blockA.Compare("RateOfBlock(блок)");
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0068ED00

int SteeringLimitCase() {
    using Fn = float NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068ed00);

    const short marks[] = {0, 1, 2, -1};
    int bad = 0;
    unsigned label = 0;
    for (unsigned m = 0; m < sizeof(marks) / sizeof(marks[0]); ++m) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            ResetAll();
            g_blockA.Seed(0x48, kValues[i]);
            g_object.SeedPointer(0xa0, g_blockA);
            g_blockB.SeedShort(0xc8, marks[m]);
            g_blockB.Seed(0x8c, kValues[(i + 3) % kValueCount]);
            const float mine = nfs::math::SteeringLimit(g_object.Ours(),
                                                        g_blockB.Ours());
            const float theirs = original(g_object.Theirs(), g_blockB.Theirs());
            bad += CompareOne("SteeringLimit", label++, mine, theirs);
            bad += g_object.Compare("SteeringLimit(объект)");
            bad += g_blockA.Compare("SteeringLimit(владелец)");
            bad += g_blockB.Compare("SteeringLimit(второй)");
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0068D2C0

int BackwardsDragRateCase() {
    using Fn = float NFS_THISCALL(const void*, unsigned, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0068d2c0);

    int bad = 0;
    unsigned label = 0;
    for (unsigned index = 0; index < 4; ++index) {
        for (unsigned i = 0; i < kValueCount; ++i) {
            for (unsigned s = 0; s < kValueCount; s += 4) {
                ResetAll();
                g_blockA.Seed((index >> 1) * 4 + 0x38, kValues[s]);
                g_object.SeedPointer(0x2c, g_blockA);
                const float mine = nfs::math::BackwardsDragRate(g_object.Ours(),
                                                                index,
                                                                kValues[i]);
                const float theirs = original(g_object.Theirs(), index,
                                              kValues[i]);
                bad += CompareOne("BackwardsDragRate", label++, mine, theirs);
                bad += g_object.Compare("BackwardsDragRate(объект)");
                bad += g_blockA.Compare("BackwardsDragRate(таблица)");
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x0066BC60

// Ответ снимается во всю ширину регистра: оригинал не округляет его ни разу,
// и сужение обеих сторон до float погасило бы ровно то расхождение, ради
// которого разбор и стои́т. Концы отрезка при этом обязаны двигаться -- на
// паре 10.0 и -4.0, стоявшей здесь прежде, разность точна, и лишние биты
// умножения взяться неоткуда.
int LerpBetweenOwnerEndsCase() {
    using Fn = long double(const void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0066bc60);

    static const float kEnds[4][2] = {{10.0f, -4.0f},
                                      {7000.0f, 800.0f},
                                      {6987.65f, 812.34f},
                                      {0.30000001f, 0.1f}};

    int bad = 0;
    unsigned label = 0;
    for (unsigned nudged = 0; nudged < 2; ++nudged) {
        for (unsigned e = 0; e < 4; ++e) {
            for (unsigned t = 0; t < kValueCount; ++t) {
                for (unsigned a = 0; a < kValueCount; a += 3) {
                    ResetAll();
                    g_blockB.Seed(0x0c, kValues[t]);
                    g_blockC.Seed(0x58, kEnds[e][0]);
                    g_blockC.Seed(0x5c, kEnds[e][1]);
                    g_blockA.Seed(0x18, kValues[a]);
                    // Оба объекта ссылаются на свои блоки через одно и то же
                    // поле +0x08; второй несёт параметр, первый — концы
                    // отрезка.
                    g_object.SeedPointer(0x08, g_blockC);
                    Twin<0x200>& second = g_blockB;
                    (void)second;
                    const long double mine = nfs::math::LerpBetweenOwnerEnds(
                        g_object.Ours(), g_object.Ours(),
                        nudged ? g_blockA.Ours() : nullptr);
                    const long double theirs = original(
                        g_object.Theirs(), g_object.Theirs(),
                        nudged ? g_blockA.Theirs() : nullptr);
                    bad += CompareWideOne("LerpBetweenOwnerEnds", label++, mine,
                                          theirs);
                    bad += g_object.Compare("LerpBetweenOwnerEnds(объект)");
                    bad += g_blockA.Compare("LerpBetweenOwnerEnds(поправка)");
                    bad += g_blockC.Compare("LerpBetweenOwnerEnds(концы)");
                }
            }
        }
    }
    return bad;
}

// ------------------------------------------------------- 0x004A06F0

int ReadPackedCountCase() {
    using Fn = bool NFS_THISCALL(const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004a06f0);

    const unsigned short counts[] = {0, 1, 255, 256, 65535, 32768};
    const unsigned char divisors[] = {0, 1, 2, 255};

    int bad = 0;
    unsigned label = 0;
    for (unsigned flag = 0; flag < 2; ++flag) {
        for (unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
            for (unsigned d = 0; d < sizeof(divisors) / sizeof(divisors[0]);
                 ++d) {
                ResetAll();
                unsigned short packed = counts[c];
                memcpy(static_cast<char*>(g_blockA.Ours()) + 0x0a, &packed,
                       sizeof packed);
                memcpy(static_cast<char*>(g_blockA.Theirs()) + 0x0a, &packed,
                       sizeof packed);
                g_object.SeedPointer(0x0c, g_blockA);
                g_object.SeedByte(0x14, static_cast<unsigned char>(flag));
                g_object.SeedByte(0x15, divisors[d]);

                float mine = 0.0f;
                float theirs = 0.0f;
                const bool mineOk = nfs::math::ReadPackedCount(g_object.Ours(),
                                                               &mine);
                const bool theirsOk = original(g_object.Theirs(), &theirs);
                bad += CompareBool("ReadPackedCount(ответ)", label, mineOk,
                                   theirsOk);
                bad += CompareOne("ReadPackedCount", label++, mine, theirs);
                bad += g_object.Compare("ReadPackedCount(объект)");
                bad += g_blockA.Compare("ReadPackedCount(блок)");
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00651b50, "RunSettlingSpring", RunSettlingSpringCase);
NFS_DIFF_CASE(0x004ba510, "StoreInterval@4ba510", StoreInterval4ba510Case);
NFS_DIFF_CASE(0x004b0680, "StoreInterval@4b0680", StoreInterval4b0680Case);
NFS_DIFF_CASE(0x0056cb20, "StoreRangeAndStart", StoreRangeAndStartCase);
NFS_DIFF_CASE(0x00690660, "ResetRunFields", ResetRunFieldsCase);
NFS_DIFF_CASE(0x006931e0, "ResetRateFields", ResetRateFieldsCase);
NFS_DIFF_CASE(0x00626ec0, "FieldBelowKindMark", FieldBelowKindMarkCase);
NFS_DIFF_CASE(0x0066bb30, "StateOfBlock", StateOfBlockCase);
NFS_DIFF_CASE(0x005d8bc0, "WithinTolerance", WithinToleranceCase);
NFS_DIFF_CASE(0x007cd9c0, "DivisionIsFaulty", DivisionIsFaultyCase);
NFS_DIFF_CASE(0x006970c0, "RescaleByNewRate", RescaleByNewRateCase);
NFS_DIFF_CASE(0x0068e570, "RateOfBlock", RateOfBlockCase);
NFS_DIFF_CASE(0x0068ed00, "SteeringLimit", SteeringLimitCase);
NFS_DIFF_CASE(0x0068d2c0, "BackwardsDragRate", BackwardsDragRateCase);
NFS_DIFF_CASE(0x0066bc60, "LerpBetweenOwnerEnds", LerpBetweenOwnerEndsCase);
NFS_DIFF_CASE(0x004a06f0, "ReadPackedCount", ReadPackedCountCase);
