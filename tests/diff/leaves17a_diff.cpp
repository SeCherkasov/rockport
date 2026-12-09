#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/stl/algorithms/fillrecords.h"

// Разборы семнадцатой партии, первый блок: двадцать девять подмен по
// двадцати шести телам (0x0041DDA0 повторяет 0x0041DD00, а 0x00466F20 и
// 0x00469760 — 0x004450C0, байт в байт).
//
// Как устроен разбор с памятью — как и в шестнадцатой партии: обе стороны
// работают по ОДНОМУ адресу. Сперва наша реализация от исходного состояния
// буфера, снимок; потом буфер восстанавливается и по нему идёт оригинал. Так
// сравниваются и содержимое, и ответ.
//
// Ответ шириной в байт (0x004B1DD0, 0x00514DF0) кладётся в unsigned и
// сравнивается четырьмя байтами: CompareWords идёт словами и на длине в один
// байт не сравнивает ВООБЩЕ НИЧЕГО.
//
// Глобальные слова образа, которые разбор выставляет сам и возвращает как
// было: 0x008EB344, 0x00890BF0 (множители 0x00404390), 0x0090DABC (голова
// списка 0x0044AC30), 0x00912840, 0x00912848, 0x009AAB58, 0x009B2C14
// (0x004B1DD0), 0x00912860 + i*0x68 и +4 при i от 0 до 3 (таблица
// 0x004AF470), 0x0091C170 и 0x008F23E8 (0x00502820).
//
// Чего разбор НЕ делает и почему:
//   0x0041DD00, 0x0041DDA0 не зовутся с нулевым назначением;
//   0x00425B50 с нулевым назначением проверяется только при count 0 и 1:
//     проверка на ноль стоит ВНУТРИ цикла, указатель растёт независимо от
//     неё, и второй оборот пишет по адресу 0x0C (0x20) — повторять падение
//     нечем;
//   0x0044AC30, 0x0044B430, 0x00502820 не зовутся со списком, где ссылка
//     нулевая: оригинал превращает её в нулевой узел, часовому она не равна,
//     и следующий оборот читает по адресу 0x10 (0x0C). Наша реализация в
//     этом месте отвечает нулём — расхождение известно и стендом не
//     проверяемо;
//   0x0045F1C0 не зовётся с нулевым шагом: `div edi` даёт #DE у обоих;
//   0x004B1EC0 не зовётся с индексом вроде 0x80000000: адрес заворачивается;
//   0x004B0040 не проходит ветку «несравнимо» у fcomp — сравниваемое число
//     приходит из `fild`, NaN там взяться неоткуда.


namespace nfs::math {
float* NFS_THISCALL Subtract3_4102f0(const float* self, float* out,
                                     const float* rhs);
void* Identity_4450c0(void* matrix);
}  // namespace nfs::math

namespace nfs::world {
void NFS_THISCALL UnpackTriple_404390(const void* self, float* out);
int bIsSlotPoolFull(const void* self);
}  // namespace nfs::world

namespace nfs::anim {
void* RecordAt_445630(int index);
void* FindNode_44ac30(const void* key);
void* NFS_THISCALL FindByField0c_44b430(void* self, const void* key);
unsigned NFS_THISCALL Compose_492790(void* self, const void* first,
                                     const void* second);
}  // namespace nfs::anim

namespace nfs::attrib {
int NFS_THISCALL Sum_452440(const void* self);
void* Attrib_GetCollectionParent(const void* self);
}  // namespace nfs::attrib

namespace nfs::memory {
int NFS_THISCALL IndexOf_45f1c0(const void* self, const void* item);
}  // namespace nfs::memory

namespace nfs::frontend {
void* NFS_THISCALL Advance_45f2c0(void* self);
int NFS_THISCALL HasValue_466bf0(const void* self);
int NFS_THISCALL Check_469120(const void* self);
bool Matches_514df0(void* owner, const void* key);
void SetPair38_5155e0(void* self, unsigned first, unsigned second);
void* NFS_THISCALL FirstWithField20_516a90(const void* self);
}  // namespace nfs::frontend

namespace nfs::audio {
int NFS_THISCALL FindEntry_4af470(const void* self, unsigned first,
                                  unsigned second, unsigned third,
                                  unsigned fourth);
int NFS_THISCALL PushEntry_4b0040(void* self, float first, float second,
                                  int millis, int tag);
unsigned char IsWorldDataStreaming(const void* pointer);
void* NFS_THISCALL SlotAt_4b1ec0(void* self, int index);
}  // namespace nfs::audio

namespace nfs::render {
int NFS_THISCALL Gather_4fb420(void* self, unsigned* out, int index);
void* NotifyLibOfDeletion(void* self);
void* Find_502820(unsigned key);
}  // namespace nfs::render

namespace {

using nfs::diff::CompareWords;

// ------------------------------------------------------------ инструменты ----

const unsigned kArena = 0x4000;

unsigned char gWork[kArena];
unsigned char gSeed[kArena];
unsigned char gOurs[kArena];

void Reseed() {
    memcpy(gWork, gSeed, sizeof gWork);
}

void KeepOurs() {
    memcpy(gOurs, gWork, sizeof gOurs);
}

int CompareArena(const char* what) {
    return CompareWords(what, gOurs, gWork, sizeof gWork);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

// Слово образа, взятое на время разбора и возвращённое на выходе.
class Borrowed {
public:
    explicit Borrowed(unsigned address)
        : slot_(&Global<unsigned>(address)), was_(*slot_) {}
    ~Borrowed() { *slot_ = was_; }
    Borrowed(const Borrowed&) = delete;
    Borrowed& operator=(const Borrowed&) = delete;
    void Set(unsigned value) { *slot_ = value; }
    void Set(const void* value) {
        *slot_ = static_cast<unsigned>(reinterpret_cast<unsigned long>(value));
    }

private:
    unsigned* slot_;
    unsigned was_;
};

// Заполнить арену чем-то узнаваемым: нули прячут промах в поле, которого
// никто не пишет.
void Sprinkle() {
    for (unsigned index = 0; index < kArena; ++index) {
        gSeed[index] = static_cast<unsigned char>(0x40u + (index * 7u) % 0xa0u);
    }
}

unsigned Word(const void* pointer) {
    return static_cast<unsigned>(reinterpret_cast<unsigned long>(pointer));
}

float AsFloat(unsigned bits) {
    return __builtin_bit_cast(float, bits);
}

// -------------------------------------------------- 0x00404390 тройка ----

// Три знаковых байта на общий множитель. Множитель считается один раз и
// остаётся в st(1) на все три умножения, поэтому округляется до float только
// произведение; наша реализация держит его в double, и вопрос, совпадает ли
// это, стенд решает, а чтение — нет.
int UnpackTripleCase() {
    using Fn = void NFS_THISCALL(const void*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00404390);

    // Оба множителя — слова образа: 0x008EB344 в .data, 0x00890BF0 в .rdata,
    // и стенд открывает обе секции на запись.
    Borrowed scaleA(0x008eb344);
    Borrowed scaleB(0x00890bf0);

    static const unsigned kScales[] = {
        0x3bfa00fau,  // 0.00762951 — то, что лежит по 0x008EB344
        0x3c010204u,  // 0.00787402 — то, что лежит по 0x00890BF0
        0x00000000u, 0x80000000u, 0x3f800000u, 0x7f7fffffu,
        0x00000001u, 0x7f800000u, 0x7fc00000u,
    };
    static const unsigned kMagnitudes[] = {0u, 1u, 0x7fffu, 0x8000u, 0xffffu};
    static const int kBytes[] = {-128, -1, 0, 1, 127};

    const unsigned scales = sizeof kScales / sizeof kScales[0];
    const unsigned mags = sizeof kMagnitudes / sizeof kMagnitudes[0];
    const unsigned bytes = sizeof kBytes / sizeof kBytes[0];

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned s = 0; s < scales; ++s) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            scaleA.Set(pass == 0 ? kScales[s] : 0x3f800000u);
            scaleB.Set(pass == 0 ? 0x3c010204u : kScales[s]);
            for (unsigned m = 0; m < mags; ++m) {
                for (unsigned b = 0; b < bytes; ++b) {
                    Reseed();
                    char* const self = reinterpret_cast<char*>(gWork + 0x100);
                    At<unsigned short>(self, 0xe) =
                        static_cast<unsigned short>(kMagnitudes[m]);
                    At<signed char>(self, 0x13) =
                        static_cast<signed char>(kBytes[b]);
                    At<signed char>(self, 0x14) =
                        static_cast<signed char>(kBytes[(b + 1) % bytes]);
                    At<signed char>(self, 0x15) =
                        static_cast<signed char>(kBytes[(b + 2) % bytes]);
                    memcpy(gSeed, gWork, sizeof gSeed);

                    float* const out =
                        reinterpret_cast<float*>(gWork + 0x200);
                    nfs::world::UnpackTriple_404390(self, out);
                    KeepOurs();
                    Reseed();
                    original(self, out);
                    snprintf(what, sizeof what, "triple[%u,%u,%u,%u]", s, pass,
                             m, b);
                    bad += CompareArena(what);
                }
            }
        }
    }

    // На месте. Все четыре поля оригинал читает ДО того, как загрузит адрес
    // ответа, поэтому `out` разрешено накрывать сам объект — в том числе те
    // самые байты +0x13..+0x15.
    scaleA.Set(0x3bfa00fau);
    scaleB.Set(0x3c010204u);
    Sprinkle();
    for (unsigned shape = 0; shape < 2; ++shape) {
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork + 0x100);
        At<unsigned short>(self, 0xe) = 0x1234u;
        At<signed char>(self, 0x13) = -128;
        At<signed char>(self, 0x14) = 1;
        At<signed char>(self, 0x15) = 127;
        memcpy(gSeed, gWork, sizeof gSeed);

        float* const out = reinterpret_cast<float*>(
            self + (shape == 0 ? 0x00 : 0x10));
        nfs::world::UnpackTriple_404390(self, out);
        KeepOurs();
        Reseed();
        original(self, out);
        snprintf(what, sizeof what, "triple same[%u]", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------ 0x004102F0 разность ----

int Subtract3Case() {
    using Fn = float* NFS_THISCALL(const float*, float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004102f0);

    static const unsigned kBits[] = {
        0x00000000u,  // 0.0
        0x80000000u,  // -0.0
        0x3f800000u,  // 1.0
        0xbf800000u,  // -1.0
        0x7f800000u,  // +inf
        0xff800000u,  // -inf
        0x7fc00000u,  // NaN
        0x00000001u,  // денормал
        0x7f7fffffu,  // предельный конечный
        0x00800000u,  // наименьший нормальный
    };
    const unsigned count = sizeof kBits / sizeof kBits[0];

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned a = 0; a < count; ++a) {
        for (unsigned b = 0; b < count; ++b) {
            // shape: 0 — врозь, 1 — out == self, 2 — out == rhs,
            //        3 — self == rhs, 4 — все три одно и то же.
            for (unsigned shape = 0; shape < 5; ++shape) {
                Reseed();
                float* const left = reinterpret_cast<float*>(gWork + 0x100);
                float* const right = reinterpret_cast<float*>(gWork + 0x200);
                float* const out = reinterpret_cast<float*>(gWork + 0x300);
                for (unsigned i = 0; i < 3; ++i) {
                    left[i] = AsFloat(kBits[(a + i) % count]);
                    right[i] = AsFloat(kBits[(b + i) % count]);
                }
                memcpy(gSeed, gWork, sizeof gSeed);

                const float* self = left;
                const float* rhs = right;
                float* target = out;
                if (shape == 1) { target = left; }
                if (shape == 2) { target = right; }
                if (shape == 3) { rhs = left; }
                if (shape == 4) { rhs = left; target = left; }

                float* const ours =
                    nfs::math::Subtract3_4102f0(self, target, rhs);
                KeepOurs();
                Reseed();
                float* const theirs = original(self, target, rhs);
                snprintf(what, sizeof what, "sub3[%u,%u,%u] ret", a, b, shape);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "sub3[%u,%u,%u] mem", a, b, shape);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------------------- заливки ----

// 0x0041DD00 и 0x0041DDA0 — одно тело: три слова, шаг 0x0C. 0x00425B50 —
// восемь слов, шаг 0x20. Источник у обоих читается заново каждый оборот и
// не двигается, поэтому наложение источника на назначение — не мелочь, а
// отдельная ветка поведения.
int FillsCase() {
    using FillFn = void*(void*, unsigned, const void*);
    using RecordsFn = void*(void*, unsigned, const void*);

    FillFn* const fillA = nfs::OriginalAt<FillFn>(0x0041dd00);
    FillFn* const fillB = nfs::OriginalAt<FillFn>(0x0041dda0);
    RecordsFn* const records = nfs::OriginalAt<RecordsFn>(0x00425b50);

    static const unsigned kCounts[] = {0u, 1u, 2u, 5u, 16u};
    // shape: 0 — врозь, 1 — источник внутри уже записанного,
    //        2 — источник совпал с назначением, 3 — источник впереди.
    static const unsigned kSources[] = {0x800u, 0x104u, 0x100u, 0x180u};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned which = 0; which < 2; ++which) {
        FillFn* const original = which == 0 ? fillA : fillB;
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            for (unsigned s = 0; s < sizeof kSources / sizeof kSources[0];
                 ++s) {
                Reseed();
                void* const dest = gWork + 0x100;
                const void* const value = gWork + kSources[s];
                void* const ours =
                    nfs::stl::FillThreeWordRecords(dest, kCounts[c], value);
                KeepOurs();
                Reseed();
                void* const theirs = original(dest, kCounts[c], value);
                snprintf(what, sizeof what, "fill%u[%u,%u] ret", which, c, s);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "fill%u[%u,%u] mem", which, c, s);
                bad += CompareArena(what);
            }
        }
    }

    for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
        for (unsigned s = 0; s < sizeof kSources / sizeof kSources[0]; ++s) {
            Reseed();
            void* const dest = gWork + 0x100;
            const void* const source = gWork + kSources[s];
            void* const ours =
                nfs::stl::FillRecords_425b50(dest, kCounts[c], source);
            KeepOurs();
            Reseed();
            void* const theirs = records(dest, kCounts[c], source);
            snprintf(what, sizeof what, "records[%u,%u] ret", c, s);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "records[%u,%u] mem", c, s);
            bad += CompareArena(what);
        }
    }
    // Нулевое назначение при одном элементе пропускает единственную запись
    // и отвечает адресом 0x20. При count 0 ответ — ноль, источник не читается.
    for (unsigned count = 0; count != 2u; ++count) {
        Reseed();
        const void* const source = count == 0 ? nullptr : gWork + 0x800;
        void* const ours = nfs::stl::FillRecords_425b50(nullptr, count, source);
        KeepOurs();
        Reseed();
        void* const theirs = records(nullptr, count, source);
        snprintf(what, sizeof what, "records null[%u] ret", count);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "records null[%u] mem", count);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------ 4x4 единичная матрица ----

int IdentityCase() {
    using Fn = void*(void*);
    static const unsigned kAddresses[] = {0x004450c0u, 0x00466f20u,
                                          0x00469760u};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned a = 0; a < sizeof kAddresses / sizeof kAddresses[0]; ++a) {
        Fn* const original = nfs::OriginalAt<Fn>(kAddresses[a]);
        Reseed();
        void* const matrix = gWork + 0x100;
        void* const ours = nfs::math::Identity_4450c0(matrix);
        KeepOurs();
        Reseed();
        void* const theirs = original(matrix);
        snprintf(what, sizeof what, "identity[%u] ret", a);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "identity[%u] mem", a);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// --------------------------------------------- 0x00445630 запись по номеру ----

// Ни одного чтения памяти: либо адрес внутри таблицы 0x008930B0, либо
// 0x00890978. Границы проверены знаково с обоих концов.
int RecordAtCase() {
    using Fn = void*(int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00445630);

    static const int kIndices[] = {
        static_cast<int>(0x80000000u), -2, -1, 0, 1, 0x13, 0x14, 0x15, 0x16,
        0x7fffffff,
    };

    int bad = 0;
    char what[64];
    for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
        void* const ours = nfs::anim::RecordAt_445630(kIndices[i]);
        void* const theirs = original(kIndices[i]);
        snprintf(what, sizeof what, "record445630[%u]", i);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// -------------------------------------------------------------- списки ----

int ListsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    // 0x0044AC30. Голова в 0x0090DABC, ссылка в +4, часовой — 0x0090DAB8.
    // Ключ сравнивается с первым словом объекта, на который смотрит +0x10.
    {
        using Fn = void*(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0044ac30);
        Borrowed head(0x0090dabc);

        for (unsigned shape = 0; shape < 5; ++shape) {
            Reseed();
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x100),
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
            };
            char* const owners[3] = {
                reinterpret_cast<char*>(gWork + 0x500),
                reinterpret_cast<char*>(gWork + 0x600),
                reinterpret_cast<char*>(gWork + 0x700),
            };
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned>(owners[i], 0) = 0x1000u + i;
                At<char*>(nodes[i], 0x10) = owners[i];
                At<unsigned>(nodes[i], 4) =
                    i == 2 ? 0x0090dabcu : Word(nodes[i + 1]) + 4u;
            }
            // shape 4 — пустой список: голова показывает прямо на часового.
            head.Set(shape == 4 ? 0x0090dabcu : Word(nodes[0]) + 4u);
            memcpy(gSeed, gWork, sizeof gSeed);

            const void* const key =
                reinterpret_cast<const void*>(0x1000u + shape);
            void* const ours = nfs::anim::FindNode_44ac30(key);
            void* const theirs = original(key);
            snprintf(what, sizeof what, "findnode[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x0044B430. Та же форма ссылок, но голова — поле +0x10 объекта, ключ
    // лежит в +0x0C узла, а часовой — this+0x0C, то есть ссылка this+0x10.
    {
        using Fn = void* NFS_THISCALL(void*, const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0044b430);

        for (unsigned shape = 0; shape < 5; ++shape) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x40);
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x100),
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
            };
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned>(nodes[i], 0xc) = 0x2000u + i;
                At<unsigned>(nodes[i], 4) =
                    i == 2 ? Word(self) + 0x10u : Word(nodes[i + 1]) + 4u;
            }
            At<unsigned>(self, 0x10) =
                shape == 4 ? Word(self) + 0x10u : Word(nodes[0]) + 4u;
            memcpy(gSeed, gWork, sizeof gSeed);

            const void* const key =
                reinterpret_cast<const void*>(0x2000u + shape);
            void* const ours = nfs::anim::FindByField0c_44b430(self, key);
            void* const theirs = original(self, key);
            snprintf(what, sizeof what, "find0c[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x00502820. Голова в 0x0091C170, ключ в +0x0C, а конец обхода отвечает
    // не нулём, а объектом из 0x008F23E8.
    {
        using Fn = void*(unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00502820);
        Borrowed head(0x0091c170);
        Borrowed fallback(0x008f23e8);

        for (unsigned shape = 0; shape < 5; ++shape) {
            Reseed();
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x100),
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
            };
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned>(nodes[i], 0xc) = 0x3000u + i;
                At<unsigned>(nodes[i], 4) =
                    i == 2 ? 0x0091c170u : Word(nodes[i + 1]) + 4u;
            }
            head.Set(shape == 4 ? 0x0091c170u : Word(nodes[0]) + 4u);
            fallback.Set(gWork + 0xa00);
            memcpy(gSeed, gWork, sizeof gSeed);

            const unsigned key = 0x3000u + shape;
            void* const ours = nfs::render::Find_502820(key);
            void* const theirs = original(key);
            snprintf(what, sizeof what, "find502820[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x00516A90. Проверка на ноль стоит на СУММЕ [this]+0xD8, а не на поле,
    // поэтому объект с [this] == 0xFFFFFF28 — отдельная ветка.
    {
        using Fn = void* NFS_THISCALL(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00516a90);

        for (unsigned shape = 0; shape < 6; ++shape) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x40);
            char* const holder = reinterpret_cast<char*>(gWork + 0x900);
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x100),
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
            };
            // shape 0 — сумма нулевая; shape 1 — цепочки нет; shape 2..4 —
            // поле +0x20 стоит у первого, второго, третьего; shape 5 — ни у
            // кого.
            At<unsigned>(self, 0) =
                shape == 0 ? 0xffffff28u : Word(holder) - 0xd8u;
            At<char*>(holder, 0xc) = shape == 1 ? nullptr : nodes[0];
            for (unsigned i = 0; i < 3; ++i) {
                At<char*>(nodes[i], 0x20) =
                    (shape >= 2 && shape - 2u == i)
                        ? reinterpret_cast<char*>(gWork + 0xb00)
                        : nullptr;
                At<char*>(nodes[i], 8) = i == 2 ? nullptr : nodes[i + 1];
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            void* const ours = nfs::frontend::FirstWithField20_516a90(self);
            void* const theirs = original(self);
            snprintf(what, sizeof what, "first20[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }
    return bad;
}

// ------------------------------------------------------ мелкие чтения ----

int AccessorsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    // 0x00452440. Цепочка +0x04 -> +0x14 -> +0x08 -> +0x14, плюс +0x08
    // первого узла. Пустая цепочка отвечает нулём; сложение проверяется и на
    // переполнении.
    {
        using Fn = int NFS_THISCALL(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00452440);
        static const int kLeft[] = {0, 1, -1, 0x7fffffff,
                                    static_cast<int>(0x80000000u)};
        for (unsigned nul = 0; nul < 2; ++nul) {
            for (unsigned v = 0; v < sizeof kLeft / sizeof kLeft[0]; ++v) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork + 0x40);
                char* const node = reinterpret_cast<char*>(gWork + 0x100);
                char* const a = reinterpret_cast<char*>(gWork + 0x200);
                char* const b = reinterpret_cast<char*>(gWork + 0x300);
                At<char*>(self, 4) = nul != 0u ? nullptr : node;
                At<char*>(node, 0x14) = a;
                At<char*>(a, 8) = b;
                At<int>(b, 0x14) = kLeft[v];
                At<int>(node, 8) = kLeft[(v + 1) % 5u];
                memcpy(gSeed, gWork, sizeof gSeed);

                const int ours = nfs::attrib::Sum_452440(self);
                const int theirs = original(self);
                snprintf(what, sizeof what, "sum[%u,%u]", nul, v);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x00452920. Ноль на входе — ноль на выходе.
    {
        using Fn = void*(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00452920);
        for (unsigned nul = 0; nul < 2; ++nul) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x100);
            At<char*>(self, 0x10) = reinterpret_cast<char*>(gWork + 0x400);
            memcpy(gSeed, gWork, sizeof gSeed);
            const void* const argument =
                nul != 0u ? nullptr : static_cast<const void*>(self);
            void* const ours = nfs::attrib::Attrib_GetCollectionParent(argument);
            void* const theirs = original(argument);
            snprintf(what, sizeof what, "field10[%u]", nul);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x0045F140. `sub; neg; sbb; inc` — единица на РАВЕНСТВЕ. Пары взяты и
    // такие, у которых разность переполняет знаковый int.
    {
        using Fn = int(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0045f140);
        static const unsigned kValues[] = {
            0u, 1u, 0xffffffffu, 0x7fffffffu, 0x80000000u,
        };
        const unsigned count = sizeof kValues / sizeof kValues[0];
        for (unsigned a = 0; a < count; ++a) {
            for (unsigned b = 0; b < count; ++b) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork + 0x100);
                At<unsigned>(self, 0x18) = kValues[a];
                At<unsigned>(self, 0x2c) = kValues[b];
                memcpy(gSeed, gWork, sizeof gSeed);
                const int ours = nfs::world::bIsSlotPoolFull(self);
                const int theirs = original(self);
                snprintf(what, sizeof what, "eq[%u,%u]", a, b);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x0045F2C0. Ответ — узел ДО шага; глубина растёт всегда, а вот
    // наибольшая переписывается только когда новая строго больше.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0045f2c0);
        static const int kDepths[] = {-1, 0, 1, 5};
        static const int kBests[] = {-1, 0, 1, 2, 6};
        for (unsigned nul = 0; nul < 2; ++nul) {
            for (unsigned d = 0; d < sizeof kDepths / sizeof kDepths[0]; ++d) {
                for (unsigned m = 0; m < sizeof kBests / sizeof kBests[0];
                     ++m) {
                    Reseed();
                    char* const self = reinterpret_cast<char*>(gWork + 0x40);
                    char* const node = reinterpret_cast<char*>(gWork + 0x100);
                    At<char*>(self, 0x10) = nul != 0u ? nullptr : node;
                    At<int>(self, 0x18) = kDepths[d];
                    At<int>(self, 0x1c) = kBests[m];
                    At<char*>(node, 0) = reinterpret_cast<char*>(gWork + 0x200);
                    memcpy(gSeed, gWork, sizeof gSeed);

                    void* const ours = nfs::frontend::Advance_45f2c0(self);
                    KeepOurs();
                    Reseed();
                    void* const theirs = original(self);
                    snprintf(what, sizeof what, "advance[%u,%u,%u] ret", nul,
                             d, m);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "advance[%u,%u,%u] mem", nul,
                             d, m);
                    bad += CompareArena(what);
                }
            }
        }
        Sprinkle();
    }

    // 0x00466BF0. Ноль и 0x7FFFFFFF значат «не задано».
    {
        using Fn = int NFS_THISCALL(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00466bf0);
        static const unsigned kValues[] = {
            0u, 1u, 0x7ffffffeu, 0x7fffffffu, 0x80000000u, 0xffffffffu,
        };
        for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x100);
            At<unsigned>(self, 0) = kValues[v];
            memcpy(gSeed, gWork, sizeof gSeed);
            const int ours = nfs::frontend::HasValue_466bf0(self);
            const int theirs = original(self);
            snprintf(what, sizeof what, "hasvalue[%u]", v);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x00469120. Бит 2 байта +0x12C и байт +0 равный двум — оба условия по
    // очереди.
    {
        using Fn = int NFS_THISCALL(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00469120);
        static const unsigned kFlags[] = {0x00u, 0x04u, 0xfbu, 0xffu};
        static const unsigned kKinds[] = {0x00u, 0x01u, 0x02u, 0x03u, 0xffu};
        for (unsigned f = 0; f < sizeof kFlags / sizeof kFlags[0]; ++f) {
            for (unsigned k = 0; k < sizeof kKinds / sizeof kKinds[0]; ++k) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork + 0x100);
                At<unsigned char>(self, 0x12c) =
                    static_cast<unsigned char>(kFlags[f]);
                At<unsigned char>(self, 0) =
                    static_cast<unsigned char>(kKinds[k]);
                memcpy(gSeed, gWork, sizeof gSeed);
                const int ours = nfs::frontend::Check_469120(self);
                const int theirs = original(self);
                snprintf(what, sizeof what, "check469120[%u,%u]", f, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x004B1EC0. Проверена только верхняя граница, и знаково: отрицательный
    // номер читает ниже массива у обоих. Объект отодвинут от начала арены
    // ровно за этим.
    {
        using Fn = void* NFS_THISCALL(void*, int);
        Fn* const original = nfs::OriginalAt<Fn>(0x004b1ec0);
        static const int kIndices[] = {-8, -1, 0, 1, 3, 4, 5, 0x7fffffff};
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork + 0x800);
        for (int slot = -8; slot < 8; ++slot) {
            At<unsigned>(self, static_cast<unsigned>(0x14 + slot * 4)) =
                0x5000u + static_cast<unsigned>(slot + 8);
        }
        memcpy(gSeed, gWork, sizeof gSeed);
        for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
            void* const ours = nfs::audio::SlotAt_4b1ec0(self, kIndices[i]);
            void* const theirs = original(self, kIndices[i]);
            snprintf(what, sizeof what, "slot4b1ec0[%u]", i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x004FDFD0. Обнуляет +0x0C и отдаёт аргумент.
    {
        using Fn = void*(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x004fdfd0);
        Reseed();
        void* const self = gWork + 0x100;
        void* const ours = nfs::render::NotifyLibOfDeletion(self);
        KeepOurs();
        Reseed();
        void* const theirs = original(self);
        bad += CompareWords("clear0c ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("clear0c mem");
        Sprinkle();
    }
    return bad;
}

// ---------------------------------------- 0x0045F1C0 номер в цепочке блоков ----

// Деление беззнаковое, а частное потом проверяется ЗНАКОВО: указатель ниже
// блока даёт огромное частное, которое читается как отрицательное и уводит на
// следующий блок. Обе половины взяты как есть; нулевой шаг в стенд не
// берётся — `div` даёт #DE у обоих.
int IndexOfCase() {
    using Fn = int NFS_THISCALL(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f1c0);

    static const unsigned kStrides[] = {1u, 4u, 0x10u};
    static const int kCounts[] = {0, 1, 3};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned s = 0; s < sizeof kStrides / sizeof kStrides[0]; ++s) {
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            Reseed();
            char* const blocks[3] = {
                reinterpret_cast<char*>(gWork + 0x000),
                reinterpret_cast<char*>(gWork + 0x400),
                reinterpret_cast<char*>(gWork + 0x800),
            };
            for (unsigned i = 0; i < 3; ++i) {
                At<int>(blocks[i], 0x24) = kCounts[c];
                At<unsigned>(blocks[i], 0x28) = kStrides[s];
                At<char*>(blocks[i], 8) = i == 2 ? nullptr : blocks[i + 1];
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            // Пробы: ниже первого блока, начало каждого блока, второй и
            // последний элемент, первый элемент ЗА концом, и адрес выше всего.
            const void* probes[16];
            unsigned probeCount = 0;
            probes[probeCount++] = blocks[0] + 0x20;
            for (unsigned i = 0; i < 3; ++i) {
                probes[probeCount++] = blocks[i] + 0x30;
                probes[probeCount++] =
                    blocks[i] + 0x30 + kStrides[s];
                probes[probeCount++] =
                    blocks[i] + 0x30 +
                    kStrides[s] * static_cast<unsigned>(kCounts[c]);
            }
            probes[probeCount++] = gWork + 0x3000;

            for (unsigned p = 0; p < probeCount; ++p) {
                const int ours =
                    nfs::memory::IndexOf_45f1c0(blocks[0], probes[p]);
                const int theirs = original(blocks[0], probes[p]);
                snprintf(what, sizeof what, "indexof[%u,%u,%u]", s, c, p);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }

            // Пустой объект: оригинал отвечает -1, не читая ничего.
            const int oursNull = nfs::memory::IndexOf_45f1c0(nullptr, probes[0]);
            const int theirsNull = original(nullptr, probes[0]);
            snprintf(what, sizeof what, "indexof null[%u,%u]", s, c);
            bad += CompareWords(what, &oursNull, &theirsNull, sizeof oursNull);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------- 0x00492790 сборка ----

// Порядок операторов — оригинала: +0x0C обнуляется ДО чтения first[+0x0C], а
// +0x2C — до чтения second[+0x00]. Разбор зовёт функцию и на месте, где эти
// два обнуления как раз попадают в источник.
int ComposeCase() {
    using Fn = unsigned NFS_THISCALL(void*, const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00492790);

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned shape = 0; shape < 6; ++shape) {
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork + 0x100);
        char* first = reinterpret_cast<char*>(gWork + 0x300);
        char* second = reinterpret_cast<char*>(gWork + 0x400);
        switch (shape) {
            case 1: first = self; break;
            case 2: second = self; break;
            case 3: second = self + 0x2c; break;
            case 4: first = self + 0x04; break;
            case 5: first = self; second = self + 0x2c; break;
            default: break;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        const unsigned ours = nfs::anim::Compose_492790(self, first, second);
        KeepOurs();
        Reseed();
        const unsigned theirs = original(self, first, second);
        snprintf(what, sizeof what, "compose[%u] ret", shape);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "compose[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------- 0x004AF470 поиск в таблице образа ----

// Записи по 0x68 байт лежат с 0x00912860 — это неинициализированный хвост
// .data, и разбор выставляет первые четыре пары ключей сам. Счёт берётся из
// +0xA0 объекта и проверяется знаково (`jle`), поэтому в пробы входит и
// отрицательный.
int FindEntryCase() {
    using Fn = int NFS_THISCALL(const void*, unsigned, unsigned, unsigned,
                                unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004af470);

    Borrowed key0(0x00912860u), value0(0x00912864u);
    Borrowed key1(0x009128c8u), value1(0x009128ccu);
    Borrowed key2(0x00912930u), value2(0x00912934u);
    Borrowed key3(0x00912998u), value3(0x0091299cu);

    key0.Set(0x1111u); value0.Set(0x2222u);
    key1.Set(0x3333u); value1.Set(0x4444u);
    key2.Set(0x1111u); value2.Set(0x5555u);
    key3.Set(0x6666u); value3.Set(0x7777u);

    static const int kCounts[] = {-1, 0, 1, 2, 3, 4};
    static const unsigned kFirst[] = {0x1111u, 0x3333u, 0x6666u, 0x1111u,
                                      0x9999u};
    static const unsigned kSecond[] = {0x2222u, 0x4444u, 0x7777u, 0x5555u,
                                       0x0000u};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
        for (unsigned q = 0; q < sizeof kFirst / sizeof kFirst[0]; ++q) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x100);
            At<int>(self, 0xa0) = kCounts[c];
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours = nfs::audio::FindEntry_4af470(
                self, kFirst[q], kSecond[q], 0xdeadbeefu, 0xfeedfaceu);
            const int theirs =
                original(self, kFirst[q], kSecond[q], 0xdeadbeefu,
                         0xfeedfaceu);
            snprintf(what, sizeof what, "findentry[%u,%u]", c, q);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

// --------------------------------------------- 0x004B0040 запись отсчёта ----

// Пять слотов, шестая запись отвергается. При штатном счётчике 0..5
// сравниваем оригинал; повреждённый счётчик проверяем отдельно: наше тело
// отвергает его без записи, тогда как оригинал выходит за границу массива.
//
// Ветка «несравнимо» у fcomp недостижима: сравниваемое приходит из `fild` и
// NaN там не бывает. Зато `fild` — единственный правильный способ прочесть
// миллисекунды: наша реализация приводит их к float, и на 0x7FFFFFFF это
// разные числа, если приведение округляет раньше умножения.
int PushEntryCase() {
    using Fn = int NFS_THISCALL(void*, float, float, int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b0040);

    static const int kCounts[] = {0, 1, 2, 3, 4, 5};
    static const int kMillis[] = {
        0, 1, -1, 999, 1000, 1000000, 0x01000001, 0x7fffffff,
        static_cast<int>(0x80000000u),
    };
    static const unsigned kFloats[] = {
        0x00000000u,  // 0.0
        0x80000000u,  // -0.0
        0x3f800000u,  // 1.0
        0x7f800000u,  // +inf
        0xff800000u,  // -inf
        0x7fc00000u,  // тихий NaN
        0x7f800001u,  // сигнальный NaN — `fld` оригинала его успокаивает
        0x00000001u,  // денормал
    };

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
        for (unsigned m = 0; m < sizeof kMillis / sizeof kMillis[0]; ++m) {
            for (unsigned f = 0; f < sizeof kFloats / sizeof kFloats[0]; ++f) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork + 0x100);
                At<int>(self, 0x6c) = kCounts[c];
                memcpy(gSeed, gWork, sizeof gSeed);

                const float first = AsFloat(kFloats[f]);
                const float second =
                    AsFloat(kFloats[(f + 1u) %
                                    (sizeof kFloats / sizeof kFloats[0])]);
                const int ours = nfs::audio::PushEntry_4b0040(
                    self, first, second, kMillis[m], 0x33);
                KeepOurs();
                Reseed();
                const int theirs =
                    original(self, first, second, kMillis[m], 0x33);
                snprintf(what, sizeof what, "push4b0040[%u,%u,%u] ret", c, m,
                         f);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "push4b0040[%u,%u,%u] mem", c, m,
                         f);
                bad += CompareArena(what);
            }
        }
    }

    static const int kInvalidCounts[] = {
        -1, -2, 6, 0x7fffffff, static_cast<int>(0x80000000u),
    };
    for (int count : kInvalidCounts) {
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork + 0x100);
        At<int>(self, 0x6c) = count;
        memcpy(gSeed, gWork, sizeof gSeed);
        const int ours = nfs::audio::PushEntry_4b0040(
            self, 1.0f, 2.0f, 1000, 0x33);
        const int refused = -1;
        snprintf(what, sizeof what, "push4b0040 invalid %d ret", count);
        bad += CompareWords(what, &ours, &refused, sizeof ours);
        snprintf(what, sizeof what, "push4b0040 invalid %d unchanged", count);
        bad += CompareWords(what, gWork, gSeed, sizeof gWork);
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------ 0x004B1DD0 проверка указателя ----

// Указатель ни разу не разыменовывается, поэтому годится любое значение.
// Сравнения БЕЗЗНАКОВЫЕ, границы блока сами считаются «снаружи», и база с
// длиной берутся такими, чтобы сумма и переполняла тоже.
int CheckPointerCase() {
    using Fn = unsigned char(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004b1dd0);

    Borrowed base(0x00912840);
    Borrowed length(0x00912848);
    Borrowed flagA(0x009b2c14);
    Borrowed flagB(0x009aab58);

    struct Block { unsigned base; unsigned length; };
    static const Block kBlocks[] = {
        {0x00010000u, 0x00000100u},
        {0x00010000u, 0x00000000u},
        {0x00000000u, 0x00000100u},
        {0xfffffff0u, 0x00000020u},
    };
    static const int kOffsets[] = {-1, 0, 1, 0xff, 0x100, 0x101};

    int bad = 0;
    char what[64];

    for (unsigned b = 0; b < sizeof kBlocks / sizeof kBlocks[0]; ++b) {
        base.Set(kBlocks[b].base);
        length.Set(kBlocks[b].length);
        for (unsigned fa = 0; fa < 2; ++fa) {
            for (unsigned fb = 0; fb < 2; ++fb) {
                flagA.Set(fa);
                flagB.Set(fb);
                for (unsigned o = 0;
                     o < sizeof kOffsets / sizeof kOffsets[0] + 1u; ++o) {
                    const unsigned address =
                        o == 0u
                            ? 0u
                            : kBlocks[b].base +
                                  static_cast<unsigned>(kOffsets[o - 1u]);
                    const void* const pointer =
                        reinterpret_cast<const void*>(address);
                    const unsigned ours = nfs::audio::IsWorldDataStreaming(pointer);
                    const unsigned theirs = original(pointer);
                    snprintf(what, sizeof what, "check4b1dd0[%u,%u,%u,%u]", b,
                             fa, fb, o);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                }
            }
        }
    }
    return bad;
}

// ------------------------------------------------- 0x004FB420 сбор ----

// Второе поле объекта читается ПОСЛЕ первой записи, и запись идёт в память
// вызывающего. Разбор кладёт массив прямо на объект, чтобы эта запись попала
// в +0x20 и оригинал прочёл то, что сам только что положил.
int GatherCase() {
    using Fn = int NFS_THISCALL(void*, unsigned*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x004fb420);

    static const int kIndices[] = {-1, 0, 1, 6, 7, 8};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned shape = 0; shape < 4; ++shape) {
        for (unsigned where = 0; where < 2; ++where) {
            for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0];
                 ++i) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork + 0x600);
                char* const held = reinterpret_cast<char*>(gWork + 0x900);
                At<char*>(self, 0x1c) =
                    (shape & 1u) != 0u ? held : nullptr;
                At<char*>(self, 0x20) =
                    (shape & 2u) != 0u ? held : nullptr;
                At<unsigned>(held, 0x3c) = 0x5a5a5a5au;
                memcpy(gSeed, gWork, sizeof gSeed);

                unsigned* const out =
                    where == 0u
                        ? reinterpret_cast<unsigned*>(gWork + 0x200)
                        : reinterpret_cast<unsigned*>(self);
                const int ours =
                    nfs::render::Gather_4fb420(self, out, kIndices[i]);
                KeepOurs();
                Reseed();
                const int theirs = original(self, out, kIndices[i]);
                snprintf(what, sizeof what, "gather[%u,%u,%u] ret", shape,
                         where, i);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "gather[%u,%u,%u] mem", shape,
                         where, i);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------ 0x00514DF0 совпадение ----

// Ответ строится в одном `al`, поэтому кладётся в unsigned: CompareWords на
// длине в байт не сравнивает ничего. Последняя пара сравнивается ЗНАКОВО
// (`jg`), и равенство ещё считается совпадением.
int MatchesCase() {
    using Fn = unsigned char(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00514df0);

    static const int kLefts[] = {-1, 0, 1, 0x7fffffff,
                                 static_cast<int>(0x80000000u)};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned shape = 0; shape < 4; ++shape) {
        for (unsigned a = 0; a < sizeof kLefts / sizeof kLefts[0]; ++a) {
            for (unsigned b = 0; b < sizeof kLefts / sizeof kLefts[0]; ++b) {
                Reseed();
                char* const owner = reinterpret_cast<char*>(gWork + 0x100);
                char* const held = reinterpret_cast<char*>(gWork + 0x300);
                const void* const key =
                    reinterpret_cast<const void*>(0x7000u);
                At<char*>(owner, 0x54) = shape == 1 ? nullptr : held;
                At<unsigned>(held, 0x30) = shape == 2 ? 0x7001u : 0x7000u;
                At<int>(held, 0x10) = kLefts[a];
                At<int>(held, 0xc) = kLefts[b];
                memcpy(gSeed, gWork, sizeof gSeed);

                void* const argument =
                    shape == 0 ? nullptr : static_cast<void*>(owner);
                const unsigned ours =
                    nfs::frontend::Matches_514df0(argument, key) ? 1u : 0u;
                const unsigned theirs = original(argument, key);
                snprintf(what, sizeof what, "matches[%u,%u,%u]", shape, a, b);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------- 0x005155E0 пара 0x38 ----

// Switch по +0x18 — switch только на словах: обе руки таблицы делают одно и
// то же, первая проваливается во вторую, туда же приходит и умолчание. Разбор
// проходит по всем двенадцати типам и по обеим сторонам границы, а таблицу и
// карту байт оригинал читает из образа сам.
int SetPairCase() {
    using Fn = void(void*, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005155e0);

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned kind = 0; kind < 15; ++kind) {
        for (unsigned where = 0; where < 2; ++where) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork + 0x100);
            char* const target = reinterpret_cast<char*>(gWork + 0x300);
            At<unsigned>(self, 0x18) = kind;
            At<char*>(self, 0x2c) = where == 0u ? target : self;
            At<unsigned>(self, 0x1c) = 0x000000ffu;
            memcpy(gSeed, gWork, sizeof gSeed);

            nfs::frontend::SetPair38_5155e0(self, 0xaaaaaaaau, 0xbbbbbbbbu);
            KeepOurs();
            Reseed();
            original(self, 0xaaaaaaaau, 0xbbbbbbbbu);
            snprintf(what, sizeof what, "setpair38[%u,%u]", kind, where);
            bad += CompareArena(what);
        }
    }

    // Пустой объект: оригинал уходит сразу, не читая +0x2C.
    {
        Reseed();
        nfs::frontend::SetPair38_5155e0(nullptr, 1u, 2u);
        KeepOurs();
        Reseed();
        original(nullptr, 1u, 2u);
        bad += CompareArena("setpair38 null");
    }
    Sprinkle();
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00404390, "UnpackTriple_404390", UnpackTripleCase);
NFS_DIFF_CASE(0x004102f0, "Subtract3_4102f0", Subtract3Case);
NFS_DIFF_CASE(0x0041dd00, "заливки партии 17", FillsCase);
NFS_DIFF_CASE(0x004450c0, "Identity_4450c0", IdentityCase);
NFS_DIFF_CASE(0x00445630, "RecordAt_445630", RecordAtCase);
NFS_DIFF_CASE(0x0044ac30, "списки партии 17", ListsCase);
NFS_DIFF_CASE(0x00452440, "мелкие чтения партии 17", AccessorsCase);
NFS_DIFF_CASE(0x0045f1c0, "IndexOf_45f1c0", IndexOfCase);
NFS_DIFF_CASE(0x00492790, "Compose_492790", ComposeCase);
NFS_DIFF_CASE(0x004af470, "FindEntry_4af470", FindEntryCase);
NFS_DIFF_CASE(0x004b0040, "PushEntry_4b0040", PushEntryCase);
NFS_DIFF_CASE(0x004b1dd0, "IsWorldDataStreaming", CheckPointerCase);
NFS_DIFF_CASE(0x004fb420, "Gather_4fb420", GatherCase);
NFS_DIFF_CASE(0x00514df0, "Matches_514df0", MatchesCase);
NFS_DIFF_CASE(0x005155e0, "SetPair38_5155e0", SetPairCase);
