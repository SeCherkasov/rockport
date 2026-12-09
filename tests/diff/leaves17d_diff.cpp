#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы семнадцатой партии, четвёртый блок: двадцать шесть тел по двадцати
// семи адресам. Ни одна из подмен блока не делает вызова и не уходит за
// пределы образа, поэтому оригинал зовётся по адресу и сравнивается побайтно.
//
// Как устроен разбор с памятью — как и в пятнадцатой и шестнадцатой партиях:
// обе стороны работают по ОДНОМУ адресу. Сперва наша реализация от исходного
// состояния буфера, снимок (KeepOurs); потом буфер восстанавливается (Reseed)
// и по нему идёт оригинал; сравниваются и ответ, и содержимое. Так же
// сверяются функции, которые ничего не пишут: расхождение в арене у такой
// означает лишнюю запись, и молча её пропускать нельзя.
//
// Глобальные слова образа, которые подмены блока читают
//   (0x009BAF78 с шагом 0x14 — шестнадцать штук, 0x009C21FC, 0x009C2188,
//    0x009C21F8, 0x009C21F4, 0x009C218C, 0x009C2954, 0x009C2958, 0x009C295C,
//    0x009C2960, 0x009C2A60 с шагом 8 — восемь штук, 0x009C3F54, 0x009C3F58)
// или пишут (0x009BAF78 с шагом 0x14, 0x009C2964), разбор выставляет сам и
// возвращает как было.
//
// Чего разбор НЕ делает и почему:
//   0x00806F24 не зовётся с вероятностью 0 и 0x100 и с диапазоном ниже 0x80 —
//     на них диапазон после ветки способен стать нулём, и нормализация
//     оригинала зацикливается: наша делает ровно то же, повторять зависание
//     нечем;
//   0x00852D60 и 0x00853010 не зовутся с нулевым модулем — `idiv` на ноль
//     это исключение у обеих сторон;
//   0x007E9D50 не проходит третью ветку особого случая (ширина не 4 и не 8):
//     в неё пускают только коды 0x79 и 0x7B, а таблица 0x008C1798 отдаёт по
//     ним ровно 4 и 8, и ветка недостижима из самого оригинала.

namespace nfs::math {
unsigned ByteSwap_83fac0(unsigned value);
}  // namespace nfs::math

namespace nfs::egami {
int SizeOf_7e9d50(const void* self);
}  // namespace nfs::egami

namespace nfs::thread {
unsigned ReleaseSlot_7ec567(unsigned handle);
}  // namespace nfs::thread

namespace nfs::file {
unsigned ReadBigEndian_7f08ff(const unsigned char* bytes, int width);
void* RecordFor_8622cc(int handle);
}  // namespace nfs::file

namespace nfs::input {
void* NFS_THISCALL Construct_7f3432(void* self);
}  // namespace nfs::input

namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
}  // namespace nfs::video

namespace nfs::audio {
int Reset_81d582(void* record);
void* RemoveRecord_81eae9(unsigned key);
int SumForEntry_82221f(int index);
int NextInGroup_8223c3(int index, int* cursor);
int LinkOrSelf_822476(int index);
void* EntryAt_823e2d(void* block, int index);
int ActivateAny_82e3e0(unsigned request);
int Validate_831304(void* self);
int LookupSlot_831cd3(const void* probe, void** out);
void* RecordEnd_832f5b(void* record);
}  // namespace nfs::audio

namespace nfs::net {
int SetPair24_837100(void* self, unsigned value, unsigned context);
int SetPair58_837130(void* self, unsigned value, unsigned context);
int IsClear_838160(const void* owner);
unsigned RemoveSlot_83e2f0(void* self, int index);
void* FieldAt14_83e3a0(const void* owner);
int TakeSlot_840530(void* owner, unsigned first, unsigned second,
                    unsigned third);
int NFS_REGPARM3 CompareNoCase_84c580(const char* left, const char* right);
int NFS_REGPARM3 BucketOf_852d60(int unused_eax, const char* text,
                                 int unused_ecx, const void* table);
unsigned RemoveByKey_853010(void* table, int key);
}  // namespace nfs::net

namespace {

using nfs::diff::CompareWords;

// ------------------------------------------------------------ инструменты ----

// Арена шире, чем нужно любому одному разбору: 0x00840530 адресует тридцать
// две записи от +0x18A0 своего объекта, то есть доходит до +0x1A20.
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

template <class T, unsigned N>
constexpr unsigned Count(const T (&)[N]) {
    return N;
}

// Слово образа, взятое на время разбора и возвращённое на выходе.
class Borrowed {
public:
    explicit Borrowed(unsigned address)
        : slot_(&Global<unsigned>(address)), was_(*slot_) {}
    ~Borrowed() { *slot_ = was_; }
    void Set(unsigned value) { *slot_ = value; }
    void Set(const void* value) {
        *slot_ = static_cast<unsigned>(reinterpret_cast<unsigned long>(value));
    }

private:
    unsigned* slot_;
    unsigned was_;
};

// То же для ряда слов с постоянным шагом. Borrowed берёт одно слово, а
// 0x009BAF78 — это шестнадцать записей по двадцать байт, из которых функция
// трогает только первое поле каждой; 0x009C2A60 — восемь пар по восемь байт,
// из которых читается только первое слово. Держать по шестнадцать объектов
// Borrowed поимённо незачем.
class BorrowedStride {
public:
    BorrowedStride(unsigned address, unsigned stride, unsigned count)
        : address_(address), stride_(stride), count_(count) {
        for (unsigned index = 0; index < count_; ++index) {
            was_[index] = Global<unsigned>(address_ + index * stride_);
        }
    }
    ~BorrowedStride() {
        for (unsigned index = 0; index < count_; ++index) {
            Global<unsigned>(address_ + index * stride_) = was_[index];
        }
    }
    void Set(unsigned index, unsigned value) {
        Global<unsigned>(address_ + index * stride_) = value;
    }
    void Set(unsigned index, const void* value) {
        Set(index, static_cast<unsigned>(reinterpret_cast<unsigned long>(value)));
    }
    unsigned Get(unsigned index) const {
        return Global<unsigned>(address_ + index * stride_);
    }
    void Snapshot(unsigned* out) const {
        for (unsigned index = 0; index < count_; ++index) {
            out[index] = Get(index);
        }
    }

private:
    unsigned address_;
    unsigned stride_;
    unsigned count_;
    unsigned was_[16];
};

// Заполнить арену чем-то узнаваемым: нули прячут промах в поле, которого никто
// не пишет.
void Sprinkle() {
    for (unsigned index = 0; index < kArena; ++index) {
        gSeed[index] = static_cast<unsigned char>(0x40u + (index * 7u) % 0xa0u);
    }
}

// --------------------------------------------------- 0x007E9D50 размер ----

// Особый случай ловится ПОЛНЫМ сравнением поля +0x14 с 0x79 и 0x7B
// (`cmp edx,0x79`), а в таблицу 0x008C1798 идёт только младший байт
// (`and eax,0xff`): 0xFFFFFF79 обязан пройти мимо особого случая и всё-таки
// попасть в ячейку 0x79. Третья ветка особого случая (ширина не 4 и не 8)
// недостижима: таблица по 0x79 отдаёт 4, по 0x7B — 8.
int SizeOf7e9d50Case() {
    using Fn = int(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007e9d50);

    static const unsigned kFormats[] = {
        0u, 5u, 0x79u, 0x7au, 0x7bu, 0x7fu, 0x179u, 0xffffff79u, 0xffffff7bu,
    };
    // Код единиц берётся младшим байтом: 0x16 даёт 0x20, 0x88 даёт 1,
    // 0x1FF даёт 0 — нулевой множитель это отдельная ветка суммы.
    static const unsigned kUnits[] = {0u, 1u, 5u, 0x16u, 0x88u, 0x1ffu};
    // Ноль здесь — вход в особый случай; 0x7FFFFFFF и 0x80000000 переполняют
    // умножение, после которого деление на восемь ЗНАКОВОЕ (cdq/and 7/sar 3).
    static const int kBits[] = {
        0, 1, 7, -1, 0x7fffffff, static_cast<int>(0x80000000u),
    };

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned f = 0; f < Count(kFormats); ++f) {
        for (unsigned u = 0; u < Count(kUnits); ++u) {
            for (unsigned b = 0; b < Count(kBits); ++b) {
                for (unsigned tail = 0; tail < 2u; ++tail) {
                    Reseed();
                    At<unsigned>(gWork, 0x14) = kFormats[f];
                    At<unsigned>(gWork, 0x54) = kUnits[u];
                    At<int>(gWork, 0x5c) = kBits[b];
                    At<int>(gWork, 0x60) = tail == 0u ? 0 : 1;
                    memcpy(gSeed, gWork, sizeof gSeed);

                    const int ours = nfs::egami::SizeOf_7e9d50(gWork);
                    KeepOurs();
                    Reseed();
                    const int theirs = original(gWork);
                    snprintf(what, sizeof what, "sizeof[%u,%u,%u,%u] ret", f, u,
                             b, tail);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "sizeof[%u,%u,%u,%u] mem", f, u,
                             b, tail);
                    bad += CompareArena(what);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------- 0x007EC567 отдать слот ----

// Шестнадцать записей по двадцать байт по 0x009BAF78; функция читает и пишет
// только первое поле каждой. Раскладки: искомое в начале, в середине, в конце,
// два одинаковых слота (побеждает первый), нет вовсе, и таблица из одних
// нулей — на нулевом хэндле она совпадает на первом же шаге.
int ReleaseSlot7ec567Case() {
    using Fn = unsigned(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007ec567);

    BorrowedStride table(0x009baf78u, 0x14u, 16u);

    static const unsigned kHandles[] = {
        0u, 1u, 7u, 0x10u, 0x7fffffffu, 0x80000000u, 0xffffffffu,
    };

    int bad = 0;
    char what[80];
    for (unsigned h = 0; h < Count(kHandles); ++h) {
        for (unsigned shape = 0; shape < 6u; ++shape) {
            unsigned before[16];
            for (unsigned i = 0; i < 16u; ++i) {
                before[i] = shape == 5u ? 0u : 0x5000u + i;
            }
            if (shape == 1u) { before[0] = kHandles[h]; }
            if (shape == 2u) { before[7] = kHandles[h]; }
            if (shape == 3u) { before[15] = kHandles[h]; }
            if (shape == 4u) {
                before[3] = kHandles[h];
                before[9] = kHandles[h];
            }

            for (unsigned i = 0; i < 16u; ++i) { table.Set(i, before[i]); }
            const unsigned ours =
                nfs::thread::ReleaseSlot_7ec567(kHandles[h]);
            unsigned after[16];
            table.Snapshot(after);

            for (unsigned i = 0; i < 16u; ++i) { table.Set(i, before[i]); }
            const unsigned theirs = original(kHandles[h]);
            unsigned now[16];
            table.Snapshot(now);

            snprintf(what, sizeof what, "release[%u,%u] ret", h, shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "release[%u,%u] table", h, shape);
            bad += CompareWords(what, after, now, sizeof after);
        }
    }
    return bad;
}

// ------------------------------------------ 0x007F08FF старший вперёд ----

// Ширина сверяется на РАВЕНСТВО с 1, 2, 3 и 4; всё прочее — ноль.
int ReadBigEndian7f08ffCase() {
    using Fn = unsigned(const unsigned char*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x007f08ff);

    static const int kWidths[] = {
        -1, 0, 1, 2, 3, 4, 5, 0x7fffffff, static_cast<int>(0x80000000u),
    };
    static const unsigned char kBytes[][4] = {
        {0x00, 0x00, 0x00, 0x00}, {0xff, 0xff, 0xff, 0xff},
        {0x80, 0x00, 0x00, 0x01}, {0x12, 0x34, 0x56, 0x78},
        {0x00, 0xff, 0x00, 0x80},
    };

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < Count(kBytes); ++v) {
        for (unsigned w = 0; w < Count(kWidths); ++w) {
            Reseed();
            unsigned char* const bytes = gWork + 0x100;
            memcpy(bytes, kBytes[v], 4);
            memcpy(gSeed, gWork, sizeof gSeed);

            const unsigned ours =
                nfs::file::ReadBigEndian_7f08ff(bytes, kWidths[w]);
            KeepOurs();
            Reseed();
            const unsigned theirs = original(bytes, kWidths[w]);
            snprintf(what, sizeof what, "bigend[%u,%u] ret", v, w);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "bigend[%u,%u] mem", v, w);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------- 0x007F3432 конструктор ----

int Construct7f3432Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007f3432);

    // Шесть обычных mov подряд, выравнивания оригинал не требует, поэтому
    // объект ставится и по чётному, и по нечётному адресу.
    static const unsigned kOffsets[] = {0u, 1u, 0x102u};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned o = 0; o < Count(kOffsets); ++o) {
        Reseed();
        void* const self = gWork + kOffsets[o];
        void* const ours = nfs::input::Construct_7f3432(self);
        KeepOurs();
        Reseed();
        void* const theirs = original(self);
        snprintf(what, sizeof what, "ctor7f3432[%u] ret", o);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "ctor7f3432[%u] mem", o);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x00806F24 шаг декодера ----

// Диапазон, код, счётчик битов и позиция в потоке — всё в арене, поток байт
// тоже. Вероятность держится в 1..255, диапазон не ниже 0x80: за этими
// границами `bound` или `range - bound` обращается в ноль, и нормализация
// зацикливается у обеих сторон одинаково.
//
// Счётчик битов ноль взят намеренно: `dec` делает из него 0xFFFFFFFF, добора
// байта не происходит, и поле +0xC всё равно записывается — но только если
// нормализация вообще шла.
int DecodeBit806f24Case() {
    using Fn = int(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00806f24);

    static const unsigned kProbabilities[] = {1u, 2u, 0x40u, 0x80u, 0xfeu,
                                              0xffu};
    static const unsigned kRanges[] = {
        0x80u, 0x81u, 0xffu, 0x100u, 0x1000u, 0x7fffffffu, 0x80000000u,
        0xffffffffu,
    };
    static const unsigned kCodes[] = {
        0u,          1u,          0x00ffffffu, 0x01000000u,
        0x7f000000u, 0x80000000u, 0xfe000000u, 0xffffffffu,
    };
    static const unsigned kBits[] = {0u, 1u, 2u, 8u};

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned p = 0; p < Count(kProbabilities); ++p) {
        for (unsigned r = 0; r < Count(kRanges); ++r) {
            for (unsigned c = 0; c < Count(kCodes); ++c) {
                for (unsigned b = 0; b < Count(kBits); ++b) {
                    Reseed();
                    At<unsigned>(gWork, 4) = kRanges[r];
                    At<unsigned>(gWork, 8) = kCodes[c];
                    At<unsigned>(gWork, 0xc) = kBits[b];
                    At<unsigned>(gWork, 0x10) = 0u;
                    At<unsigned char*>(gWork, 0x14) = gWork + 0x800;
                    memcpy(gSeed, gWork, sizeof gSeed);

                    const int ours =
                        nfs::video::DecodeBit_806f24(gWork,
                                                       kProbabilities[p]);
                    KeepOurs();
                    Reseed();
                    const int theirs = original(gWork, kProbabilities[p]);
                    snprintf(what, sizeof what, "decode[%u,%u,%u,%u] ret", p, r,
                             c, b);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "decode[%u,%u,%u,%u] mem", p, r,
                             c, b);
                    bad += CompareArena(what);
                }
            }
        }
    }

    // Поток байт, указывающий на сам объект: оригинал читает байт до того, как
    // запишет позицию, и такой вызов на месте он допускает.
    for (unsigned r = 0; r < Count(kRanges); ++r) {
        Reseed();
        At<unsigned>(gWork, 4) = kRanges[r];
        At<unsigned>(gWork, 8) = 0x40000000u;
        At<unsigned>(gWork, 0xc) = 1u;
        At<unsigned>(gWork, 0x10) = 0x20u;
        At<unsigned char*>(gWork, 0x14) = gWork;
        memcpy(gSeed, gWork, sizeof gSeed);

        const int ours = nfs::video::DecodeBit_806f24(gWork, 0x80u);
        KeepOurs();
        Reseed();
        const int theirs = original(gWork, 0x80u);
        snprintf(what, sizeof what, "decode same[%u] ret", r);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "decode same[%u] mem", r);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x0081D582 сброс записи ----

int Reset81d582Case() {
    using Fn = int(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0081d582);

    // Поле +0x14 ставится через `or`, а не `mov`: чтобы разница была видна,
    // запись подаётся и с нулями, и с уже стоящими битами.
    static const unsigned kOffsets[] = {0u, 1u, 0x100u};
    static const unsigned char kFills[] = {0x00u, 0xffu, 0xa5u};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned o = 0; o < Count(kOffsets); ++o) {
        for (unsigned f = 0; f < Count(kFills); ++f) {
            Reseed();
            void* const record = gWork + kOffsets[o];
            memset(record, kFills[f], 0x20);
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours = nfs::audio::Reset_81d582(record);
            KeepOurs();
            Reseed();
            const int theirs = original(record);
            snprintf(what, sizeof what, "reset81d582[%u,%u] ret", o, f);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "reset81d582[%u,%u] mem", o, f);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------- 0x0081EAE9 снять запись ----

// Стек записей по восемь байт, адресуемый неположительными индексами: индекс
// ноль — вершина по *(владелец+4), а +0x14 — отрицательный счёт. Ключ идёт в
// сравнение уже уменьшенным на поле +0.
int RemoveRecord81eae9Case() {
    using Fn = void*(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0081eae9);

    Borrowed holder(0x009c21fc);

    // Неотрицательный счёт — выход сразу, до всякого чтения записей.
    static const int kLimits[] = {0, 1, 0x7fffffff, -1, -2, -4, -8};
    static const unsigned kBases[] = {0u, 0x1000u};
    static const unsigned kKeys[] = {
        0u, 1u, 3u, 7u, 0x1000u, 0x1001u, 0x1003u, 0x1007u, 0x80000000u,
        0xffffffffu,
    };

    Sprinkle();
    holder.Set(gWork);

    int bad = 0;
    char what[80];
    for (unsigned l = 0; l < Count(kLimits); ++l) {
        for (unsigned b = 0; b < Count(kBases); ++b) {
            for (unsigned k = 0; k < Count(kKeys); ++k) {
                Reseed();
                void* const owner = gWork;
                int* const top = reinterpret_cast<int*>(gWork + 0x1100);
                At<unsigned>(owner, 0) = kBases[b];
                At<int*>(owner, 4) = top;
                At<int>(owner, 0xc) = 0x40;
                At<int>(owner, 0x14) = kLimits[l];
                // Восемь записей вниз от вершины: ключ и полезное слово.
                for (int slot = 0; slot < 8; ++slot) {
                    top[-slot * 2] = slot;
                    top[-slot * 2 + 1] = 0x7000 + slot;
                }
                memcpy(gSeed, gWork, sizeof gSeed);

                void* const ours = nfs::audio::RemoveRecord_81eae9(kKeys[k]);
                KeepOurs();
                Reseed();
                void* const theirs = original(kKeys[k]);
                snprintf(what, sizeof what, "removerec[%u,%u,%u] ret", l, b, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "removerec[%u,%u,%u] mem", l, b, k);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x0082221F сумма записи ----

// По 0x009C2188 сравнивается БАЙТ, а не слово: 0xFFFFFF00 гасит функцию так
// же, как ноль. Ячейки таблицы по восемь байт, используется только первое
// слово ячейки.
int SumForEntry82221fCase() {
    using Fn = int(int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0082221f);

    Borrowed gate(0x009c2188);
    Borrowed table(0x009c21f8);

    static const unsigned kGates[] = {0u, 1u, 0xffffff00u, 0xffffffffu};
    static const int kIndices[] = {0, 1, 3};
    static const int kFields[] = {
        0, 1, -1, 0x7fffffff, static_cast<int>(0x80000000u),
    };

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned g = 0; g < Count(kGates); ++g) {
        for (unsigned i = 0; i < Count(kIndices); ++i) {
            for (unsigned a = 0; a < Count(kFields); ++a) {
                for (unsigned c = 0; c < Count(kFields); ++c) {
                    Reseed();
                    unsigned char* const cells = gWork + 0x400;
                    for (unsigned slot = 0; slot < 4u; ++slot) {
                        unsigned char* const entry =
                            gWork + 0x800 + slot * 0x40;
                        At<void*>(cells, slot * 8u) = entry;
                        At<int>(entry, 0x08) = kFields[a];
                        At<int>(entry, 0x0c) = kFields[c];
                    }
                    gate.Set(kGates[g]);
                    table.Set(cells);
                    memcpy(gSeed, gWork, sizeof gSeed);

                    const int ours =
                        nfs::audio::SumForEntry_82221f(kIndices[i]);
                    KeepOurs();
                    Reseed();
                    const int theirs = original(kIndices[i]);
                    snprintf(what, sizeof what, "sum[%u,%u,%u,%u] ret", g, i, a,
                             c);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "sum[%u,%u,%u,%u] mem", g, i, a,
                             c);
                    bad += CompareArena(what);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------ 0x008223C3 следующий в группе ----

// Записи по 0x90 байт от 0x009C21F4, счёт — ЗНАКОВОЕ слово в 0x009C218C.
// Группа ноль — группа из одного: отвечает самим индексом и только на первом
// шаге, который вызывающий отмечает отрицательным курсором.
//
// Курсор ниже -1 не подаётся: оригинал прочитал бы запись перед началом
// таблицы, а память там не наша.
int NextInGroup8223c3Case() {
    using Fn = int(int, int*);
    Fn* const original = nfs::OriginalAt<Fn>(0x008223c3);

    Borrowed base(0x009c21f4);
    Borrowed count(0x009c218c);

    static const unsigned char kGroups[6] = {0u, 3u, 3u, 3u, 5u, 3u};
    static const unsigned char kEnabled[6] = {1u, 1u, 0u, 1u, 1u, 1u};
    static const int kLeading[6] = {0, 0, 0, -1, 0, 5};
    static const int kIndices[] = {0, 1, 3, 4, 5};
    static const int kStarts[] = {-1, 0, 1, 3, 5, 6, 100};
    // Младшее слово читается со знаком: 0xFFFF — это счёт -1, выход сразу.
    static const unsigned kCounts[] = {0u, 3u, 6u, 0xffffu};

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned c = 0; c < Count(kCounts); ++c) {
        for (unsigned i = 0; i < Count(kIndices); ++i) {
            for (unsigned s = 0; s < Count(kStarts); ++s) {
                Reseed();
                for (unsigned slot = 0; slot < 6u; ++slot) {
                    unsigned char* const record = gWork + slot * 0x90;
                    At<unsigned char>(record, 0x26) = kGroups[slot];
                    At<unsigned char>(record, 0x6d) = kEnabled[slot];
                    At<int>(record, 0) = kLeading[slot];
                }
                At<int>(gWork, 0x2000) = kStarts[s];
                base.Set(gWork);
                count.Set(kCounts[c]);
                memcpy(gSeed, gWork, sizeof gSeed);

                int* const cursor = reinterpret_cast<int*>(gWork + 0x2000);
                const int ours =
                    nfs::audio::NextInGroup_8223c3(kIndices[i], cursor);
                KeepOurs();
                Reseed();
                const int theirs = original(kIndices[i], cursor);
                snprintf(what, sizeof what, "nextgroup[%u,%u,%u] ret", c, i, s);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "nextgroup[%u,%u,%u] mem", c, i, s);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------- 0x00822476 связь или сам ----

// На 0xFFFF ответ — САМ ИНДЕКС: eax после чтения не переписывается, `je`
// просто перескакивает `movsx`. Слово знаковое, поэтому 0x8000 обязан дать
// -32768, а не 32768.
int LinkOrSelf822476Case() {
    using Fn = int(int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00822476);

    Borrowed base(0x009c21f4);

    static const unsigned short kLinks[] = {0u, 1u, 0x7fffu, 0x8000u, 0xfffeu,
                                            0xffffu};
    static const int kIndices[] = {0, 1, 2, 3};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned l = 0; l < Count(kLinks); ++l) {
        for (unsigned i = 0; i < Count(kIndices); ++i) {
            Reseed();
            for (unsigned slot = 0; slot < 4u; ++slot) {
                At<unsigned short>(gWork + slot * 0x90, 0x28) = kLinks[l];
            }
            base.Set(gWork);
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours = nfs::audio::LinkOrSelf_822476(kIndices[i]);
            KeepOurs();
            Reseed();
            const int theirs = original(kIndices[i]);
            snprintf(what, sizeof what, "linkorself[%u,%u] ret", l, i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "linkorself[%u,%u] mem", l, i);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x00823E2D запись блока ----

// Граница проверяется ЗНАКОВЫМ сравнением с расширенным нулями счётом, поэтому
// отрицательный индекс её проходит и читает таблицу ниже её начала — блок
// поэтому лежит в середине арены. 0x80000000 после умножения на четыре даёт
// ноль и попадает в нулевой слот; это тоже оригинал, а не описка.
int EntryAt823e2dCase() {
    using Fn = void*(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00823e2d);

    static const unsigned short kCounts[] = {0u, 1u, 4u, 0xffffu};
    static const int kIndices[] = {
        -2, -1, 0, 1, 3, 4, 0x7fffffff, static_cast<int>(0x80000000u),
    };
    static const unsigned kOffsets[] = {0x40u, 0u, 0x80u, 0xc0u, 0x100u};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned c = 0; c < Count(kCounts); ++c) {
        for (unsigned i = 0; i < Count(kIndices); ++i) {
            Reseed();
            unsigned char* const block = gWork + 0x800;
            At<unsigned short>(block, 6) = kCounts[c];
            for (unsigned slot = 0; slot < Count(kOffsets); ++slot) {
                At<unsigned>(block, 0x14u + slot * 4u) = kOffsets[slot];
            }
            // Слоты ниже начала таблицы — их читает отрицательный индекс.
            At<unsigned>(block, 0x10) = 0x24u;
            At<unsigned>(block, 0x0c) = 0u;
            memcpy(gSeed, gWork, sizeof gSeed);

            void* const ours = nfs::audio::EntryAt_823e2d(block, kIndices[i]);
            KeepOurs();
            Reseed();
            void* const theirs = original(block, kIndices[i]);
            snprintf(what, sizeof what, "entryat[%u,%u] ret", c, i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "entryat[%u,%u] mem", c, i);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------ 0x0082E3E0 включить любую ----

// Четыре владельца по 0x009C2954 и текущий по 0x009C2964. Когда вызывающий не
// назвал канал — ни одного бита 0x0F000000, — каждый круг предлагает свой,
// 0x01000000 << i; когда назвал, всем четырём предлагается один и тот же ключ.
int ActivateAny82e3e0Case() {
    using Fn = int(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0082e3e0);

    Borrowed table0(0x009c2954);
    Borrowed table1(0x009c2958);
    Borrowed table2(0x009c295c);
    Borrowed table3(0x009c2960);
    Borrowed current(0x009c2964);
    Borrowed* const tables[4] = {&table0, &table1, &table2, &table3};

    static const unsigned kRequests[] = {
        0u,          1u,          0x01000000u, 0x02000000u, 0x0f000000u,
        0x10000000u, 0x80000000u, 0x8f000000u, 0xf0000000u, 0xffffffffu,
    };
    static const unsigned kMasks[] = {
        0u, 0x01000000u, 0x0f000000u, 0x8f000000u, 0xffffffffu,
    };

    Sprinkle();
    int bad = 0;
    char what[80];
    // shape 0 — все четверо на месте; 1 — нулевой владелец пуст; 2 — у первого
    // пусто поле +0x18; 3 — пусты нулевой и первый.
    for (unsigned shape = 0; shape < 4u; ++shape) {
        for (unsigned m = 0; m < Count(kMasks); ++m) {
            Reseed();
            unsigned char* owners[4];
            for (unsigned i = 0; i < 4u; ++i) {
                owners[i] = gWork + 0x100u * (i + 1u);
                At<unsigned>(owners[i], 0x14) =
                    kMasks[(i + m) % Count(kMasks)];
                At<void*>(owners[i], 0x18) =
                    (shape == 2u && i == 1u) ? nullptr
                                             : static_cast<void*>(gWork + 0x900);
            }
            for (unsigned i = 0; i < 4u; ++i) {
                const bool empty = (shape == 1u && i == 0u) ||
                                   (shape == 3u && i < 2u);
                if (empty) {
                    tables[i]->Set(0u);
                } else {
                    tables[i]->Set(owners[i]);
                }
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            for (unsigned r = 0; r < Count(kRequests); ++r) {
                current.Set(0u);
                const int ours =
                    nfs::audio::ActivateAny_82e3e0(kRequests[r]);
                const unsigned ourCurrent = Global<unsigned>(0x009c2964);
                KeepOurs();

                Reseed();
                current.Set(0u);
                const int theirs = original(kRequests[r]);
                const unsigned theirCurrent = Global<unsigned>(0x009c2964);

                snprintf(what, sizeof what, "activate[%u,%u,%u] ret", shape, m,
                         r);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "activate[%u,%u,%u] cur", shape, m,
                         r);
                bad += CompareWords(what, &ourCurrent, &theirCurrent,
                                    sizeof ourCurrent);
                snprintf(what, sizeof what, "activate[%u,%u,%u] mem", shape, m,
                         r);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------- 0x00831304 и 0x008313F3 проверка пары ----

// Два адреса, одно тело байт в байт. Ушедший в минус хэндл отдаётся обратно
// как есть; пустой объект — это -6; разошедшийся хэндл гасит пару и отвечает
// -3, причём -3 записывается и в саму пару.
int ValidateCaseAt(unsigned address, const char* tag) {
    using Fn = int(void*);
    Fn* const original = nfs::OriginalAt<Fn>(address);

    static const int kHandles[] = {
        -1, -3, -6, 0, 1, 0x7fffffff, static_cast<int>(0x80000000u),
    };
    static const int kStamps[] = {0, 1, -3, 0x7fffffff};

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned h = 0; h < Count(kHandles); ++h) {
        for (unsigned s = 0; s < Count(kStamps); ++s) {
            for (unsigned nul = 0; nul < 2u; ++nul) {
                Reseed();
                void* const self = gWork;
                void* const object = gWork + 0x200;
                At<void*>(self, 0) = nul != 0u ? nullptr : object;
                At<int>(self, 4) = kHandles[h];
                At<int>(object, 8) = kStamps[s];
                memcpy(gSeed, gWork, sizeof gSeed);

                const int ours = nfs::audio::Validate_831304(self);
                KeepOurs();
                Reseed();
                const int theirs = original(self);
                snprintf(what, sizeof what, "%s[%u,%u,%u] ret", tag, h, s, nul);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "%s[%u,%u,%u] mem", tag, h, s, nul);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

int Validate831304Case() { return ValidateCaseAt(0x00831304, "valid831304"); }
int Validate8313f3Case() { return ValidateCaseAt(0x008313f3, "valid8313f3"); }

// ------------------------------------------------ 0x00831CD3 поиск пары ----

// Восемь пар по восемь байт от 0x009C2A60; байты сверяются ПЕРЕКРЁСТНО:
// +9 полезной части с +2 пробы и +8 с +3. Наружу отдаётся адрес ПАРЫ, а не
// полезной части.
int LookupSlot831cd3Case() {
    using Fn = int(const void*, void**);
    Fn* const original = nfs::OriginalAt<Fn>(0x00831cd3);

    BorrowedStride slots(0x009c2a60u, 8u, 8u);

    Sprinkle();
    int bad = 0;
    char what[64];
    // shape 0 — все пусты; 1 — совпадение в нулевой; 2 — в седьмой; 3 — все
    // заняты и ни одна не подходит; 4 — во второй сходится только +9, а
    // совпадение стоит в пятой; 5 — выход указывает на саму пробу.
    for (unsigned shape = 0; shape < 6u; ++shape) {
        Reseed();
        unsigned char* const probe = gWork + 0x40;
        At<unsigned char>(probe, 2) = 0xa1u;
        At<unsigned char>(probe, 3) = 0xb2u;
        for (unsigned i = 0; i < 8u; ++i) {
            unsigned char* const payload = gWork + 0x100u + i * 0x20u;
            At<unsigned char>(payload, 9) = static_cast<unsigned char>(0x10u + i);
            At<unsigned char>(payload, 8) = static_cast<unsigned char>(0x20u + i);
        }
        const unsigned match =
            shape == 1u ? 0u : shape == 2u ? 7u : shape == 4u ? 5u
                                                              : shape == 5u ? 3u
                                                                            : 8u;
        if (match < 8u) {
            unsigned char* const payload = gWork + 0x100u + match * 0x20u;
            At<unsigned char>(payload, 9) = 0xa1u;
            At<unsigned char>(payload, 8) = 0xb2u;
        }
        if (shape == 4u) {
            // Сходится только по +9: перекрёстный порядок обязан отбросить её.
            At<unsigned char>(gWork + 0x100u + 2u * 0x20u, 9) = 0xa1u;
        }
        for (unsigned i = 0; i < 8u; ++i) {
            if (shape == 0u) {
                slots.Set(i, 0u);
            } else {
                slots.Set(i, gWork + 0x100u + i * 0x20u);
            }
        }
        void** const out = shape == 5u
                               ? reinterpret_cast<void**>(probe)
                               : reinterpret_cast<void**>(gWork + 0x900);
        memcpy(gSeed, gWork, sizeof gSeed);

        unsigned before[16];
        slots.Snapshot(before);
        const int ours = nfs::audio::LookupSlot_831cd3(probe, out);
        unsigned after[16];
        slots.Snapshot(after);
        KeepOurs();

        Reseed();
        for (unsigned i = 0; i < 8u; ++i) { slots.Set(i, before[i]); }
        const int theirs = original(probe, out);
        unsigned now[16];
        slots.Snapshot(now);

        snprintf(what, sizeof what, "lookupslot[%u] ret", shape);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "lookupslot[%u] mem", shape);
        bad += CompareArena(what);
        snprintf(what, sizeof what, "lookupslot[%u] table", shape);
        bad += CompareWords(what, after, now, 8u * sizeof(unsigned));
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x00832F5B конец записи ----

int RecordEnd832f5bCase() {
    using Fn = void*(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00832f5b);

    static const unsigned char kFirsts[] = {0u, 1u, 3u, 4u, 7u, 0x80u, 0xffu};
    static const unsigned char kSeconds[] = {0u, 1u, 3u, 0x40u, 0xffu};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned f = 0; f < Count(kFirsts); ++f) {
        for (unsigned s = 0; s < Count(kSeconds); ++s) {
            Reseed();
            unsigned char* const record = gWork + 0x100;
            At<unsigned char>(record, 2) = kFirsts[f];
            At<unsigned char>(record, 4) = kSeconds[s];
            memcpy(gSeed, gWork, sizeof gSeed);

            void* const ours = nfs::audio::RecordEnd_832f5b(record);
            KeepOurs();
            Reseed();
            void* const theirs = original(record);
            snprintf(what, sizeof what, "recordend[%u,%u] ret", f, s);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "recordend[%u,%u] mem", f, s);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------- 0x00837100 и 0x00837130 занятые пары ----

// Одна и та же форма отказа над разными парами: непустое значение поверх
// непустого слота — это -5 и ни одной записи; очистка нулём разрешена всегда.
int SetPairsCase() {
    using Fn = int(void*, unsigned, unsigned);
    Fn* const first = nfs::OriginalAt<Fn>(0x00837100);
    Fn* const second = nfs::OriginalAt<Fn>(0x00837130);

    static const unsigned kSlots[] = {0u, 1u, 0x80000000u, 0xffffffffu};
    static const unsigned kValues[] = {0u, 1u, 0x80000000u, 0xffffffffu};
    static const unsigned kContexts[] = {0u, 0x5a5a5a5au, 0xffffffffu};

    Sprinkle();
    int bad = 0;
    char what[80];
    for (unsigned which = 0; which < 2u; ++which) {
        const unsigned slotField = which == 0u ? 0x24u : 0x58u;
        for (unsigned s = 0; s < Count(kSlots); ++s) {
            for (unsigned v = 0; v < Count(kValues); ++v) {
                for (unsigned c = 0; c < Count(kContexts); ++c) {
                    Reseed();
                    At<unsigned>(gWork, slotField) = kSlots[s];
                    memcpy(gSeed, gWork, sizeof gSeed);

                    const int ours =
                        which == 0u
                            ? nfs::net::SetPair24_837100(gWork, kValues[v],
                                                             kContexts[c])
                            : nfs::net::SetPair58_837130(gWork, kValues[v],
                                                             kContexts[c]);
                    KeepOurs();
                    Reseed();
                    const int theirs =
                        which == 0u
                            ? first(gWork, kValues[v], kContexts[c])
                            : second(gWork, kValues[v], kContexts[c]);
                    snprintf(what, sizeof what, "setpair[%u,%u,%u,%u] ret",
                             which, s, v, c);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "setpair[%u,%u,%u,%u] mem",
                             which, s, v, c);
                    bad += CompareArena(what);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------- 0x00838160 всё погашено ----

// Три группы битов: 18 и 19, второй и девятый. Ответ — единица только когда
// чисты все три, то есть когда слово по +0xF8 внутреннего объекта не пересекает
// маску 0x000C0204.
int IsClear838160Case() {
    using Fn = int(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00838160);

    static const unsigned kFlags[] = {
        0u,         0x2u,       0x4u,        0x8u,        0x100u,
        0x200u,     0x400u,     0x40000u,    0x80000u,    0xc0000u,
        0xc0204u,   0x20000u,   0xfff3fdfbu, 0xffffffffu, 0x80000000u,
    };

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned f = 0; f < Count(kFlags); ++f) {
        // same == 1 — внутренний объект указывает сам на себя: оригинал такое
        // допускает, у него нет ни одной записи.
        for (unsigned same = 0; same < 2u; ++same) {
            Reseed();
            void* const owner = gWork;
            void* const inner = same != 0u ? owner
                                           : static_cast<void*>(gWork + 0x400);
            At<void*>(owner, 0) = inner;
            At<unsigned>(inner, 0xf8) = kFlags[f];
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours = nfs::net::IsClear_838160(owner);
            KeepOurs();
            Reseed();
            const int theirs = original(owner);
            snprintf(what, sizeof what, "isclear[%u,%u] ret", f, same);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "isclear[%u,%u] mem", f, same);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------- 0x0083E2F0 вынуть слот ----

// Массив указателей по +0x40 длиной +0x18; вынутый слот уходит в свободный
// список по +0x38. Индекс ниже границы +0x14 двигает и её саму.
//
// Отрицательный индекс проходит границу и читает слот НИЖЕ массива, а потом
// разыменовывает его без проверки — поэтому четыре слова под массивом
// обнулены: там он находит пустоту и выходит, а не падает.
int RemoveSlot83e2f0Case() {
    using Fn = unsigned(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083e2f0);

    static const int kCounts[] = {0, 1, 4, 8};
    static const int kBoundaries[] = {-1, 0, 2, 8};
    static const int kIndices[] = {-1, 0, 1, 3, 7, 8};

    Sprinkle();
    int bad = 0;
    char what[80];
    // alias == 1 — третий слот это сам объект: оригинал пишет в него свободный
    // список и такой вызов на месте допускает.
    for (unsigned alias = 0; alias < 2u; ++alias) {
        for (unsigned c = 0; c < Count(kCounts); ++c) {
            for (unsigned b = 0; b < Count(kBoundaries); ++b) {
                for (unsigned i = 0; i < Count(kIndices); ++i) {
                    Reseed();
                    void* const self = gWork;
                    void** const array =
                        reinterpret_cast<void**>(gWork + 0x800);
                    for (unsigned slot = 0; slot < 4u; ++slot) {
                        array[-1 - static_cast<int>(slot)] = nullptr;
                    }
                    for (unsigned slot = 0; slot < 10u; ++slot) {
                        void* const object = gWork + 0x1000u + slot * 0x40u;
                        At<unsigned>(object, 0) = 0x9000u + slot;
                        // Второй слот пуст: ветка «слота нет» отдельная.
                        array[slot] = slot == 2u ? nullptr : object;
                    }
                    if (alias != 0u) { array[3] = self; }
                    At<int>(self, 8) = 5;
                    At<int>(self, 0x10) = 6;
                    At<int>(self, 0x14) = kBoundaries[b];
                    At<int>(self, 0x18) = kCounts[c];
                    At<void*>(self, 0x38) = gWork + 0xc00;
                    At<void**>(self, 0x40) = array;
                    memcpy(gSeed, gWork, sizeof gSeed);

                    const unsigned ours =
                        nfs::net::RemoveSlot_83e2f0(self, kIndices[i]);
                    KeepOurs();
                    Reseed();
                    const unsigned theirs = original(self, kIndices[i]);
                    snprintf(what, sizeof what, "removeslot[%u,%u,%u,%u] ret",
                             alias, c, b, i);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    snprintf(what, sizeof what, "removeslot[%u,%u,%u,%u] mem",
                             alias, c, b, i);
                    bad += CompareArena(what);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------------------ 0x0083E3A0 поле +0x14 ----

int FieldAt1483e3a0Case() {
    using Fn = void*(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083e3a0);

    static const unsigned kValues[] = {0u, 1u, 0x80000000u, 0xffffffffu,
                                       0x00401000u};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < Count(kValues); ++v) {
        Reseed();
        At<unsigned>(gWork, 0x14) = kValues[v];
        memcpy(gSeed, gWork, sizeof gSeed);

        void* const ours = nfs::net::FieldAt14_83e3a0(gWork);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork);
        snprintf(what, sizeof what, "field14[%u] ret", v);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "field14[%u] mem", v);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------------- 0x0083FAC0 перестановка ----

// Оригинал переставляет байты В САМОМ аргументном слоте вызывающего и читает
// его обратно; наша реализация обходится регистром. Сверяется ответ — слот
// после возврата не читает ни один вызывающий.
int ByteSwap83fac0Case() {
    using Fn = unsigned(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083fac0);

    static const unsigned kValues[] = {
        0u, 1u, 0xffu, 0xff00u, 0xff0000u, 0xff000000u, 0x12345678u,
        0x80000000u, 0xffffffffu, 0xdeadbeefu, 0x00010203u,
    };

    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < Count(kValues); ++v) {
        const unsigned ours = nfs::math::ByteSwap_83fac0(kValues[v]);
        const unsigned theirs = original(kValues[v]);
        snprintf(what, sizeof what, "bswap83fac0[%u]", v);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// ------------------------------------------------ 0x00840530 занять слот ----

// Тридцать две записи по двенадцать байт от +0x18A0; свободна та, у которой
// первое слово это -1. Ответ — индекс с выставленным 0x1000, а не голый индекс.
int TakeSlot840530Case() {
    using Fn = int(void*, unsigned, unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x00840530);

    static const int kFree[] = {0, 1, 15, 31, -1};
    static const unsigned kFirst[] = {0u, 1u, 0x80000000u, 0xffffffffu};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned f = 0; f < Count(kFree); ++f) {
        for (unsigned v = 0; v < Count(kFirst); ++v) {
            Reseed();
            unsigned* const records =
                reinterpret_cast<unsigned*>(gWork + 0x18a0);
            for (unsigned slot = 0; slot < 32u; ++slot) {
                records[slot * 3 + 0] = 0x1234u + slot;
                records[slot * 3 + 1] = 0x2000u + slot;
                records[slot * 3 + 2] = 0x3000u + slot;
            }
            if (kFree[f] >= 0) {
                records[static_cast<unsigned>(kFree[f]) * 3] = 0xffffffffu;
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours = nfs::net::TakeSlot_840530(
                gWork, kFirst[v], 0x5a5a5a5au, 0xa5a5a5a5u);
            KeepOurs();
            Reseed();
            const int theirs =
                original(gWork, kFirst[v], 0x5a5a5a5au, 0xa5a5a5a5u);
            snprintf(what, sizeof what, "takeslot[%u,%u] ret", f, v);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "takeslot[%u,%u] mem", f, v);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ------------------------------------- 0x0084C580 сравнение без регистра ----

// Левая строка в eax, правая в edx — стекового аргумента нет вовсе. Складываются
// только 'A'..'Z', границы проверяются ЗНАКОВЫМИ сравнениями байта, поэтому
// байт со старшим битом остаётся как есть. Ответ — знаковая разность первой
// разошедшейся пары, НЕ приведённая к -1/0/1; обход кончается на терминаторе
// ЛЕВОЙ строки.
int CompareNoCase84c580Case() {
    using Fn = int NFS_REGPARM3(const char*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0084c580);

    static const char* const kLeft[] = {
        "",     "a",   "A",   "abc",   "ABC", "abc",  "abcd", "abc",
        "\x80" "z",    "z",   "@",     "[",   "AZ",   "az",   "\xff",
        "abc",  "Z",   "z",
    };
    static const char* const kRight[] = {
        "",     "a",   "a",   "ABC",   "abc", "abd",  "abc",  "abcd",
        "\x01" "z",    "\x80", "`",    "{",   "az",   "AZ",   "\x01",
        "",     "\x7a", "Z",
    };

    int bad = 0;
    char what[64];
    for (unsigned p = 0; p < Count(kLeft); ++p) {
        const int ours = nfs::net::CompareNoCase_84c580(kLeft[p], kRight[p]);
        const int theirs = original(kLeft[p], kRight[p]);
        snprintf(what, sizeof what, "nocase[%u]", p);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    // И на месте: обе стороны получают ОДИН указатель. Оригинал такое
    // допускает — он ничего не пишет и обе строки читает посимвольно.
    for (unsigned p = 0; p < Count(kLeft); ++p) {
        const int ours =
            nfs::net::CompareNoCase_84c580(kLeft[p], kLeft[p]);
        const int theirs = original(kLeft[p], kLeft[p]);
        snprintf(what, sizeof what, "nocase same[%u]", p);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// -------------------------------------------- 0x00852D60 номер корзины ----

// Строка в edx, таблица на стеке — соглашения тут нет никакого, и regparm(3) с
// двумя незаполняемыми аргументами это и означает. Проверка символа ЗНАКОВАЯ
// (`cmp cl,0x20` + `jle`), поэтому пропускается и всё до пробела включительно,
// и всякий байт со старшим битом. Байт складывается с 0x5F перед сложением —
// этим хеш и становится нечувствительным к регистру.
//
// Ноль в делителе не подаётся: это исключение у обеих сторон.
int BucketOf852d60Case() {
    using Fn = int NFS_REGPARM3(int, const char*, int, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00852d60);

    static const int kModuli[] = {1, 2, 7, 13, 0x7fffffff, -1, -7};
    static const char* const kTexts[] = {
        "",
        " ",
        "abcABC",
        "Hello, World!",
        "\x01\x02\x1f\x20\x21",
        "\xff" "\x80" "z",
        "the quick brown fox jumps over the lazy dog 0123456789",
        "~",
        "\x7f",
        "_",
    };

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned m = 0; m < Count(kModuli); ++m) {
        for (unsigned t = 0; t < Count(kTexts); ++t) {
            Reseed();
            void* const table = gWork + 0x200;
            At<int>(table, 0x10) = kModuli[m];
            memcpy(gSeed, gWork, sizeof gSeed);

            const int ours =
                nfs::net::BucketOf_852d60(0, kTexts[t], 0, table);
            KeepOurs();
            Reseed();
            const int theirs = original(0, kTexts[t], 0, table);
            snprintf(what, sizeof what, "bucketof[%u,%u] ret", m, t);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "bucketof[%u,%u] mem", m, t);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// ---------------------------------------- 0x00853010 снять запись по ключу ----

// Корзина — остаток от деления МОДУЛЯ ключа на поле +0x10, и деление знаковое:
// оригинал делает `neg` над отрицательным ключом, а `neg 0x80000000` оставляет
// его отрицательным, после чего `cdq` даёт отрицательное делимое и остаток
// выходит МЕНЬШЕ НУЛЯ. Слот при этом лежит НИЖЕ массива корзин, поэтому шестнадцать
// слов под массивом обнулены: оригинал находит там пустоту и выходит, а не падает.
//
// Наша реализация сворачивает это в беззнаковое (leaves17.cpp, RemoveByKey_853010)
// и на 0x80000000 берёт корзину 11 вместо -11. Ключ подаётся намеренно: узел с
// ним лежит в одиннадцатой корзине, так что расхождение видно и в ответе, и в
// памяти. Чинится знаковой арифметикой в самой реализации.
int RemoveByKey853010Case() {
    using Fn = unsigned(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00853010);

    const int kModulus = 13;
    const int kAliasKey = static_cast<int>(0x80000000u);
    static const int kKeys[] = {
        0, 1, -1, 13, 14, -13, 5, -5, 0x7fffffff, -0x7fffffff, 99,
        static_cast<int>(0x80000000u),
    };

    Sprinkle();
    int bad = 0;
    char what[80];
    // shape 0 — цепочки по три узла; 1 — корзины пусты; 2 — курсор +0x0C
    // указывает на первый узел каждой цепочки; 3 — курсор указывает на второй.
    for (unsigned shape = 0; shape < 4u; ++shape) {
        for (unsigned k = 0; k < Count(kKeys); ++k) {
            Reseed();
            void* const table = gWork;
            void** const buckets = reinterpret_cast<void**>(gWork + 0x800);
            // Слоты ниже массива: сюда уходит отрицательный остаток.
            for (int below = 1; below <= 16; ++below) {
                buckets[-below] = nullptr;
            }

            void* nodes[16];
            for (unsigned n = 0; n < 16u; ++n) {
                nodes[n] = gWork + 0x1000u + n * 0x20u;
                At<void*>(nodes[n], 0) = nullptr;
                At<unsigned>(nodes[n], 4) = 0xb000u + n;
                At<int>(nodes[n], 8) = 0x40000000 + static_cast<int>(n);
            }
            for (int b = 0; b < kModulus; ++b) {
                buckets[b] = nullptr;
            }
            if (shape != 1u) {
                // По три узла в трёх корзинах: 0, 1 и 11. Ключи подобраны так,
                // что |ключ| % 13 действительно даёт номер своей корзины.
                static const int kChainKeys[3][3] = {
                    {13, 26, -13},
                    {1, 14, -27},
                    {11, 24, -37},
                };
                static const int kChainBuckets[3] = {0, 1, 11};
                for (unsigned c = 0; c < 3u; ++c) {
                    void* head = nullptr;
                    for (int n = 2; n >= 0; --n) {
                        void* const node = nodes[c * 3u + static_cast<unsigned>(n)];
                        At<int>(node, 8) = kChainKeys[c][n];
                        At<void*>(node, 0) = head;
                        head = node;
                    }
                    buckets[kChainBuckets[c]] = head;
                }
                // Узел с ключом 0x80000000 — в корзине, которую посчитала бы
                // беззнаковая арифметика.
                At<int>(nodes[9], 8) = kAliasKey;
                At<void*>(nodes[9], 0) = buckets[11];
                buckets[11] = nodes[9];
            }
            At<int>(table, 0) = 7;
            At<void*>(table, 0xc) = shape == 2u   ? buckets[0]
                                    : shape == 3u ? nodes[1]
                                                  : gWork + 0x1e00;
            At<int>(table, 0x10) = kModulus;
            At<void**>(table, 0x14) = buckets;
            At<void*>(table, 0x1c) = gWork + 0x1f00;
            memcpy(gSeed, gWork, sizeof gSeed);

            const unsigned ours =
                nfs::net::RemoveByKey_853010(table, kKeys[k]);
            KeepOurs();
            Reseed();
            const unsigned theirs = original(table, kKeys[k]);
            snprintf(what, sizeof what, "removekey[%u,%u] ret", shape, k);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "removekey[%u,%u] mem", shape, k);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

// -------------------------------------------- 0x008622CC запись по номеру ----

// Младший байт номера — индекс в таблице по 0x009C3F58 длиной 0x009C3F54, шаг
// 0x30. Запись отдаётся, только если её первое слово равно ВСЕМУ номеру;
// sbb/neg в хвосте оригинала — это именно равенство, а не наоборот.
int RecordFor8622ccCase() {
    using Fn = void*(int);
    Fn* const original = nfs::OriginalAt<Fn>(0x008622cc);

    Borrowed count(0x009c3f54);
    Borrowed base(0x009c3f58);

    static const int kHandles[] = {
        -1,  0,          0xff,       0x100,      0x101,
        0x1ff, 0x2ff,    0x7fffffff, static_cast<int>(0x80000000u),
    };
    static const int kCounts[] = {0, 1, 3, 0x100, -1};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned c = 0; c < Count(kCounts); ++c) {
        for (unsigned h = 0; h < Count(kHandles); ++h) {
            Reseed();
            // Первые слова записей: у части они равны «своему» номеру, у
            // остальных нет — сходится и ветка совпадения, и ветка отказа.
            for (unsigned slot = 0; slot < 0x100u; ++slot) {
                unsigned char* const record = gWork + slot * 0x30u;
                At<int>(record, 0) =
                    (slot % 2u == 0u)
                        ? static_cast<int>(0x100u + slot)
                        : static_cast<int>(0x8000u + slot);
            }
            base.Set(gWork);
            count.Set(static_cast<unsigned>(kCounts[c]));
            memcpy(gSeed, gWork, sizeof gSeed);

            void* const ours = nfs::file::RecordFor_8622cc(kHandles[h]);
            KeepOurs();
            Reseed();
            void* const theirs = original(kHandles[h]);
            snprintf(what, sizeof what, "recordfor[%u,%u] ret", c, h);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "recordfor[%u,%u] mem", c, h);
            bad += CompareArena(what);
        }
    }
    Sprinkle();
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007e9d50, "SizeOf_7e9d50", SizeOf7e9d50Case);
NFS_DIFF_CASE(0x007ec567, "ReleaseSlot_7ec567", ReleaseSlot7ec567Case);
NFS_DIFF_CASE(0x007f08ff, "ReadBigEndian_7f08ff", ReadBigEndian7f08ffCase);
NFS_DIFF_CASE(0x007f3432, "Construct_7f3432", Construct7f3432Case);
NFS_DIFF_CASE(0x00806f24, "DecodeBit_806f24", DecodeBit806f24Case);
NFS_DIFF_CASE(0x0081d582, "Reset_81d582", Reset81d582Case);
NFS_DIFF_CASE(0x0081eae9, "RemoveRecord_81eae9", RemoveRecord81eae9Case);
NFS_DIFF_CASE(0x0082221f, "SumForEntry_82221f", SumForEntry82221fCase);
NFS_DIFF_CASE(0x008223c3, "NextInGroup_8223c3", NextInGroup8223c3Case);
NFS_DIFF_CASE(0x00822476, "LinkOrSelf_822476", LinkOrSelf822476Case);
NFS_DIFF_CASE(0x00823e2d, "EntryAt_823e2d", EntryAt823e2dCase);
NFS_DIFF_CASE(0x0082e3e0, "ActivateAny_82e3e0", ActivateAny82e3e0Case);
NFS_DIFF_CASE(0x00831304, "Validate_831304", Validate831304Case);
NFS_DIFF_CASE(0x008313f3, "Validate_831304 по 0x008313F3", Validate8313f3Case);
NFS_DIFF_CASE(0x00831cd3, "LookupSlot_831cd3", LookupSlot831cd3Case);
NFS_DIFF_CASE(0x00832f5b, "RecordEnd_832f5b", RecordEnd832f5bCase);
NFS_DIFF_CASE(0x00837100, "SetPair24_837100 и SetPair58_837130", SetPairsCase);
NFS_DIFF_CASE(0x00838160, "IsClear_838160", IsClear838160Case);
NFS_DIFF_CASE(0x0083e2f0, "RemoveSlot_83e2f0", RemoveSlot83e2f0Case);
NFS_DIFF_CASE(0x0083e3a0, "FieldAt14_83e3a0", FieldAt1483e3a0Case);
NFS_DIFF_CASE(0x0083fac0, "ByteSwap_83fac0", ByteSwap83fac0Case);
NFS_DIFF_CASE(0x00840530, "TakeSlot_840530", TakeSlot840530Case);
NFS_DIFF_CASE(0x0084c580, "CompareNoCase_84c580", CompareNoCase84c580Case);
NFS_DIFF_CASE(0x00852d60, "BucketOf_852d60", BucketOf852d60Case);
NFS_DIFF_CASE(0x00853010, "RemoveByKey_853010", RemoveByKey853010Case);
NFS_DIFF_CASE(0x008622cc, "RecordFor_8622cc", RecordFor8622ccCase);
