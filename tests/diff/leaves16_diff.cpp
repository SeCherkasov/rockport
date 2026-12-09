#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/file/filesystem/file_driver.h"
#include "game/runtime/integer_shifts.h"
#include "game/string/byte_string.h"
#include "game/anim/channels/channel_interfaces.h"
#include "game/stl/algorithms/fillrecords.h"

// Разборы шестнадцатой партии. Все пятьдесят подмен разбираются здесь: партия
// подбиралась под стенд, а не под прогон — ни одна из них не делает вызова, не
// уходит за пределы своего тела и не трогает импорт, поэтому оригинал можно
// позвать по адресу и сравнить побайтно.
//
// Как устроен разбор с памятью. Обе стороны работают по ОДНОМУ адресу: сперва
// наша реализация от исходного состояния буфера, снимок; потом буфер
// восстанавливается и по нему идёт оригинал. Так сравниваются и содержимое, и
// ответ — указатели у обеих сторон одинаковы, потому что память одна, и
// пересчитывать смещения не приходится.
//
// Глобальные слова образа, которые подмены читают
//   (0x0091CF90, 0x009B0FA0, 0x0091E000, 0x0091DFE4, 0x009B09D4, 0x009B09D8,
//    0x009A3A14, 0x009A3A18, 0x009B38C0, 0x009BB13C, 0x009B392C, 0x009B37CC,
//    0x009B37D4, 0x009C2954, 0x009C2964)
// или пишут (0x009C2964, 0x00915F84, 0x00915F94, 0x00915F98), разбор
// выставляет сам и возвращает как было: иначе следующий разбор считал бы не по
// тем данным, а вторая половина пары — не по тем, что первая.
//
// Чего разбор НЕ делает и почему:
//   0x005868E0 не зовётся с нулевым узлом — оригинал в этом случае пишет по
//     адресу 4 и падает, повторять падение нечем;
//   0x007ECFEC не зовётся со строкой длиннее буфера — предела у оригинала нет;
//   0x00607CB0 не зовётся с пустой корзиной: первый узел оригинал
//     разыменовывает без проверки.

namespace nfs::math {
long double SquaredDistance_401930(const float* left, const float* right);
unsigned ByteSwap_83fa70(unsigned value);
}  // namespace nfs::math

namespace nfs::net {
void NFS_THISCALL WriteBits_78a310(void* self, unsigned value, int count);
void* NFS_THISCALL Reset_78f8a0(void* self);
unsigned Increment_83e440(void* self, int raise);
int SetPair_836fd0(void* self, unsigned first, unsigned second);
}  // namespace nfs::net

namespace nfs::frontend {
void* NFS_THISCALL TailLink_5ad440(void* self);
void* NFS_THISCALL Link_5881f0(void* self, void* node);
void* NFS_THISCALL PushEntry_5868e0(void* self, void* node);
void* NFS_THISCALL SlotAt_5dc930(void* self, unsigned index);
void* NFS_THISCALL Construct_588120(void* self, void* value);
void NFS_THISCALL SetIfZero_7412a0(void* self);
void* NFS_THISCALL MemberFor_56e360(void* self);
unsigned NFS_THISCALL Idle_5dc7d0(void* self);
void* NFS_THISCALL ClearSlot_576c90(void* self, unsigned first,
                                    unsigned second);
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first,
                                          unsigned second);
void* NFS_THISCALL FindNode_7aeca0(void* self, void* key);
void* NFS_THISCALL RecordAt_628cb0(void* /*self*/, unsigned index);
void* PayloadOf_5720b0(void* self);
void SetField8c_514fb0(void* self, unsigned value);
}  // namespace nfs::frontend

namespace nfs::world {
void* NFS_THISCALL Unlink_7267a0(void* self);
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
void StoreScalar_7696b0(float value);
void* FindByField30_744d40(void* key);
void* FindByCode_722840(int code);
void* GetAttachedDirectionalSegment(void* holder, unsigned short code);
void* Allocate_405ed0(unsigned count);
}  // namespace nfs::world

namespace nfs::attrib {
void* NFS_THISCALL HeadOrNull_452d00(void* self);
}  // namespace nfs::attrib

namespace nfs::audio {
void* NFS_THISCALL FindByField10_4d9680(void* self, void* key);
void* NFS_THISCALL Reset_4b0280(void* self);
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void* self);
void* FindCommand_82caa0(unsigned key);
unsigned ActivateTable_82e390(int index, unsigned key);
void* SlotOf_8293c0(int index);
}  // namespace nfs::audio

namespace nfs::car {
void* NFS_THISCALL ClearWord9c_487690(void* self);
void* FindStage_739940(void* key);
void* NFS_THISCALL Lookup_739730(void* self, void* first, void* second);
}  // namespace nfs::car

namespace nfs::race {
void NFS_THISCALL Advance_5e1970(void* self);
}  // namespace nfs::race

namespace nfs::file {
void* RecordFor_7ed010(unsigned index);
}  // namespace nfs::file

namespace nfs::stl {
void* FillShared_5d54a0(void* out, unsigned count, void* holder);
}  // namespace nfs::stl

namespace nfs::lua {
void* Lookup_607cb0(void* self, int key);
}  // namespace nfs::lua

namespace nfs::str {
unsigned WideLength(const unsigned short* text);
void WidenCopyN(short* out, const char* text, unsigned count);
}  // namespace nfs::str

namespace {

using nfs::diff::CompareWords;

// ------------------------------------------------------------ инструменты ----

// Арена шире, чем нужно любому одному разбору: 0x005DC7D0 читает поле +0x1964
// объекта, который лежит в ней же со смещения 0x800.
const unsigned kArena = 0x4000;

unsigned char gWork[kArena];
unsigned char gSeed[kArena];
unsigned char gOurs[kArena];

// Две таблицы, которые в арену не влезают: записи стадий для 0x00739940 и
// корзины для 0x00607CB0 (делитель доходит до 0xFF, шаг корзины двадцать байт).
unsigned char gStage[0x54u * 0xd0u];
unsigned char gBuckets[0x100u * 20u];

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
    void Set(unsigned value) { *slot_ = value; }
    void Set(const void* value) {
        *slot_ = static_cast<unsigned>(reinterpret_cast<unsigned long>(value));
    }

private:
    unsigned* slot_;
    unsigned was_;
};

// Заполнить арену чем-то узнаваемым: нули прячут промах в поле, которого никто
// не пишет.
void Sprinkle() {
    for (unsigned index = 0; index < kArena; ++index) {
        gSeed[index] = static_cast<unsigned char>(0x40u + (index * 7u) % 0xa0u);
    }
}

// ---------------------------------------------------- 64-битные сдвиги ----

const unsigned kShiftCounts[] = {
    0u,  1u,  7u,  31u, 32u, 33u, 63u, 64u, 65u, 127u, 255u, 256u, 0x101u,
};
const unsigned kShiftLows[] = {0u, 1u, 0x80000000u, 0xffffffffu, 0x0f0f0f0fu};
const unsigned kShiftHighs[] = {0u, 1u, 0x80000000u, 0xffffffffu, 0x1234abcdu};

int ShiftsCase() {
    using ShlFn = unsigned long long NFS_REGPARM3(unsigned, unsigned, unsigned);
    using SarFn = long long NFS_REGPARM3(unsigned, int, unsigned);

    ShlFn* const shl = nfs::OriginalAt<ShlFn>(0x007c8f30);
    SarFn* const sar = nfs::OriginalAt<SarFn>(0x007c66a0);

    int bad = 0;
    char what[64];
    for (unsigned l = 0; l < sizeof kShiftLows / sizeof kShiftLows[0]; ++l) {
        for (unsigned h = 0; h < sizeof kShiftHighs / sizeof kShiftHighs[0];
             ++h) {
            for (unsigned c = 0;
                 c < sizeof kShiftCounts / sizeof kShiftCounts[0]; ++c) {
                const unsigned low = kShiftLows[l];
                const unsigned high = kShiftHighs[h];
                const unsigned count = kShiftCounts[c];

                unsigned long long ours =
                    nfs::runtime::ShiftLeft64(low, high, count);
                unsigned long long theirs = shl(low, high, count);
                snprintf(what, sizeof what, "shl[%u,%u,%u]", l, h, c);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);

                long long sours = nfs::runtime::ShiftRightSigned64(
                    low, static_cast<int>(high), count);
                long long stheirs = sar(low, static_cast<int>(high), count);
                snprintf(what, sizeof what, "sar[%u,%u,%u]", l, h, c);
                bad += CompareWords(what, &sours, &stheirs, sizeof sours);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------------- strncmp ----

int StrncmpCase() {
    using Fn = int(const char*, const char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007c9470);

    // Пары подобраны так, чтобы через функцию прошли все её ветки: равные;
    // расходящиеся до и после конца строки; левая короче правой и наоборот;
    // счёт меньше длины, ровно по длине и больше её; байт со старшим битом —
    // сравнение у оригинала БЕЗЗНАКОВОЕ, и знаковое дало бы другой ответ.
    static const char* const kLeft[] = {
        "", "a", "abc", "abc", "abc", "abcd", "\x80z", "z", "abc",
    };
    static const char* const kRight[] = {
        "", "a", "abc", "abd", "ab",  "abc",  "\x01z", "\x80", "abcd",
    };
    static const unsigned kCounts[] = {0u, 1u, 2u, 3u, 4u, 8u, 100u};

    int bad = 0;
    char what[64];
    for (unsigned p = 0; p < sizeof kLeft / sizeof kLeft[0]; ++p) {
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            const int ours =
                nfs::str::bytes::ComparePrefix(kLeft[p], kRight[p], kCounts[c]);
            const int theirs = original(kLeft[p], kRight[p], kCounts[c]);
            snprintf(what, sizeof what, "strncmp[%u,%u]", p, c);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    return bad;
}

int StoreStringCase() {
    using Fn = void* NFS_THISCALL(void*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007ecfec);

    static const char* const kTexts[] = {"", "a", "hello", "0123456789abcdef"};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned t = 0; t < sizeof kTexts / sizeof kTexts[0]; ++t) {
        Reseed();
        void* const ours = nfs::file::FileDriver::ConstructNative(gWork, kTexts[t]);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork, kTexts[t]);
        snprintf(what, sizeof what, "store[%u] ret", t);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "store[%u] mem", t);
        bad += CompareArena(what);
    }
    return bad;
}

// ---------------------------------------------------------- арифметика ----

int SquaredDistanceCase() {
    using Fn = long double(const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401930);

    // Величина около 1e19 переполняет квадрат во float, но не на стеке x87 —
    // ровно та граница, на которой Length3 расходилась.
    static const float kPoints[][3] = {
        {0.0f, 0.0f, 0.0f},
        {1.0f, 2.0f, 3.0f},
        {-1.5f, 0.25f, 1e-20f},
        {1e19f, 1e19f, 1e19f},
        {3.4e38f, 1.0f, 0.0f},
        {-0.0f, 0.0f, -0.0f},
    };
    const unsigned count = sizeof kPoints / sizeof kPoints[0];

    int bad = 0;
    char what[64];
    for (unsigned a = 0; a < count; ++a) {
        for (unsigned b = 0; b < count; ++b) {
            const long double ours =
                nfs::math::SquaredDistance_401930(kPoints[a], kPoints[b]);
            const long double theirs = original(kPoints[a], kPoints[b]);
            // Только десять байт: одиннадцатый и двенадцатый — выравнивание,
            // и в них лежит что придётся.
            unsigned char ob[10], tb[10];
            memcpy(ob, &ours, sizeof ob);
            memcpy(tb, &theirs, sizeof tb);
            snprintf(what, sizeof what, "dist2[%u,%u]", a, b);
            bad += CompareWords(what, ob, tb, sizeof ob);
        }
    }
    // И на месте: оригинал читает обе точки целиком, прежде чем что-то отдать.
    const long double ours = nfs::math::SquaredDistance_401930(kPoints[1],
                                                               kPoints[1]);
    const long double theirs = original(kPoints[1], kPoints[1]);
    unsigned char ob[10], tb[10];
    memcpy(ob, &ours, sizeof ob);
    memcpy(tb, &theirs, sizeof tb);
    bad += CompareWords("dist2 same", ob, tb, sizeof ob);
    return bad;
}

int ByteSwapCase() {
    using Fn = unsigned(unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x0083fa70);

    static const unsigned kValues[] = {
        0u, 1u, 0xffu, 0xff00u, 0x12345678u, 0x80000000u, 0xffffffffu,
        0xdeadbeefu,
    };
    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
        const unsigned ours = nfs::math::ByteSwap_83fa70(kValues[v]);
        const unsigned theirs = original(kValues[v]);
        snprintf(what, sizeof what, "bswap[%u]", v);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

// --------------------------------------------------------- поток битов ----

int WriteBitsCase() {
    using Fn = void NFS_THISCALL(void*, unsigned, int);
    using ResetFn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0078a310);
    ResetFn* const reset = nfs::OriginalAt<ResetFn>(0x0078f8a0);

    // Счёт от 1 до 32 и значение, у которого биты стоят по всей ширине; каждая
    // серия пишется подряд, чтобы позиция прошла через все остатки по модулю
    // восемь и через оба хвоста — частичный байт и целые байты.
    static const int kCounts[] = {1, 2, 3, 5, 7, 8, 9, 12, 16, 17, 24, 31, 32};
    static const unsigned kValues[] = {0u, 1u, 0xffffffffu, 0xa5a5a5a5u,
                                       0x12345678u};

    Sprinkle();
    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
        Reseed();
        reset(gWork);
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            nfs::net::WriteBits_78a310(gWork, kValues[v], kCounts[c]);
        }
        KeepOurs();

        Reseed();
        reset(gWork);
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            original(gWork, kValues[v], kCounts[c]);
        }
        snprintf(what, sizeof what, "bits[%u]", v);
        bad += CompareArena(what);
    }

    // Сброс сам по себе — он же лежит в этой партии.
    Reseed();
    void* const ourReset = nfs::net::Reset_78f8a0(gWork);
    KeepOurs();
    Reseed();
    void* const theirReset = reset(gWork);
    bad += CompareWords("bits reset ret", &ourReset, &theirReset,
                        sizeof ourReset);
    bad += CompareArena("bits reset mem");
    return bad;
}

// -------------------------------------------------------------- списки ----

int ListsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    // 0x005AD440: цепочка через +8, пока байт +4 не ноль. Три формы: флаг
    // погашен сразу, один шаг, три шага.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005ad440);
        for (unsigned steps = 0; steps < 4; ++steps) {
            Reseed();
            unsigned* const nodes[4] = {
                reinterpret_cast<unsigned*>(gWork + 0x000),
                reinterpret_cast<unsigned*>(gWork + 0x100),
                reinterpret_cast<unsigned*>(gWork + 0x200),
                reinterpret_cast<unsigned*>(gWork + 0x300),
            };
            for (unsigned i = 0; i < 4; ++i) {
                reinterpret_cast<unsigned char*>(nodes[i])[4] =
                    i < steps ? 1u : 0u;
                nodes[i][2] = static_cast<unsigned>(
                    reinterpret_cast<unsigned long>(nodes[(i + 1) % 4]));
            }
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::frontend::TailLink_5ad440(gWork);
            void* const theirs = original(gWork);
            snprintf(what, sizeof what, "tail[%u]", steps);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x005881F0: узел встаёт в хвост списка с якорем на +8.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005881f0);
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork);
        char* const node = reinterpret_cast<char*>(gWork + 0x400);
        At<char*>(self, 0xc) = self + 8;   // хвост = якорь: список пуст
        At<char*>(self, 8) = self + 8;
        memcpy(gSeed, gWork, sizeof gSeed);
        void* const ours = nfs::frontend::Link_5881f0(self, node);
        KeepOurs();
        Reseed();
        void* const theirs = original(self, node);
        bad += CompareWords("link ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("link mem");
        Sprinkle();
    }

    // 0x005868E0: та же врезка плюс три курсора. Прогоняется четырежды —
    // курсоры пусты, занят только +0x28, занят только +0x24, заняты оба, —
    // потому что ветки расходятся именно по ним.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005868e0);
        for (unsigned shape = 0; shape < 4; ++shape) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork);
            char* const node = reinterpret_cast<char*>(gWork + 0x400);
            At<char*>(self, 0x10) = self + 0x10;
            At<char*>(self, 0x14) = self + 0x10;
            At<unsigned>(self, 0x1c) = 5u;
            At<char*>(self, 0x28) =
                (shape & 1u) != 0u ? reinterpret_cast<char*>(gWork + 0x600)
                                   : nullptr;
            At<char*>(self, 0x24) =
                (shape & 2u) != 0u ? reinterpret_cast<char*>(gWork + 0x700)
                                   : nullptr;
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::frontend::PushEntry_5868e0(self, node);
            KeepOurs();
            Reseed();
            void* const theirs = original(self, node);
            snprintf(what, sizeof what, "push[%u] ret", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "push[%u] mem", shape);
            bad += CompareArena(what);
        }
        Sprinkle();
    }

    // 0x007267A0: развязка. Три формы — нет владельца, нет держателя, есть оба.
    // Ответ сверяется наравне с памятью: `mov eax,[ecx]` в оригинале идёт до
    // всякого ветвления, и владелец возвращается на всех трёх путях.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x007267a0);
        for (unsigned shape = 0; shape < 3; ++shape) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork);
            char* const owner = reinterpret_cast<char*>(gWork + 0x100);
            char* const held = reinterpret_cast<char*>(gWork + 0x200);
            At<char*>(self, 0) = shape == 0 ? nullptr : owner;
            At<char*>(owner, 0x2c) = shape == 1 ? nullptr : held;
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::world::Unlink_7267a0(self);
            KeepOurs();
            Reseed();
            void* const theirs = original(self);
            snprintf(what, sizeof what, "unlink[%u] ret", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "unlink[%u] mem", shape);
            bad += CompareArena(what);
        }
        Sprinkle();
    }

    // 0x00452D00: голова списка, если он не пуст. Четыре формы: нет списка;
    // бит 0x10 стоит; бит снят и список замкнут сам на себя; бит снят и не
    // замкнут.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00452d00);
        for (unsigned shape = 0; shape < 4; ++shape) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork);
            char* const list = reinterpret_cast<char*>(gWork + 0x100);
            At<char*>(self, 8) = shape == 0 ? nullptr : list;
            At<unsigned char>(list, 0xb) = shape == 1 ? 0x10u : 0x00u;
            At<char*>(list, 4) = shape == 2 ? list
                                            : reinterpret_cast<char*>(gWork +
                                                                      0x200);
            At<char*>(list, 0) = reinterpret_cast<char*>(gWork + 0x300);
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::attrib::HeadOrNull_452d00(self);
            void* const theirs = original(self);
            snprintf(what, sizeof what, "head[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x004D9680: поиск по +0x10 в цепочке через +4.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x004d9680);
        for (unsigned wanted = 0; wanted < 5; ++wanted) {
            Reseed();
            char* const self = reinterpret_cast<char*>(gWork);
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x100),
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
            };
            At<char*>(self, 0x10) = wanted == 4 ? nullptr : nodes[0];
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned>(nodes[i], 0x10) = 0x1000u + i;
                At<char*>(nodes[i], 4) = i == 2 ? nullptr : nodes[i + 1];
            }
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const key = reinterpret_cast<void*>(0x1000u + wanted);
            void* const ours = nfs::audio::FindByField10_4d9680(self, key);
            void* const theirs = original(self, key);
            snprintf(what, sizeof what, "find10[%u]", wanted);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x005DC930: индекс ниже счёта идёт в блок на +0xC по двадцать байт, а
    // выше — в собственные слоты объекта с +0x10.
    {
        using Fn = void* NFS_THISCALL(void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x005dc930);
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork);
        At<unsigned>(self, 0) = 3u;
        At<char*>(self, 0xc) = reinterpret_cast<char*>(gWork + 0x400);
        memcpy(gSeed, gWork, sizeof gSeed);
        for (unsigned index = 0; index < 8; ++index) {
            void* const ours = nfs::frontend::SlotAt_5dc930(self, index);
            void* const theirs = original(self, index);
            snprintf(what, sizeof what, "slot[%u]", index);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }
    return bad;
}

// ------------------------------------------------- мелкие конструкторы ----

int AccessorsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00588120);
        Reseed();
        void* const value = reinterpret_cast<void*>(0x0badf00du);
        void* const ours = nfs::frontend::Construct_588120(gWork, value);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork, value);
        bad += CompareWords("ctor588120 ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("ctor588120 mem");
    }
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x004b0280);
        Reseed();
        void* const ours = nfs::audio::Reset_4b0280(gWork);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork);
        bad += CompareWords("reset4b0280 ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("reset4b0280 mem");
    }
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00487690);
        Reseed();
        void* const ours = nfs::car::ClearWord9c_487690(gWork);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork);
        bad += CompareWords("clear9c ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("clear9c mem");
    }
    {
        using Fn = void NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x007412a0);
        for (unsigned start = 0; start < 3; ++start) {
            Reseed();
            At<unsigned>(gWork, 0) = start;
            memcpy(gSeed, gWork, sizeof gSeed);
            nfs::frontend::SetIfZero_7412a0(gWork);
            KeepOurs();
            Reseed();
            original(gWork);
            snprintf(what, sizeof what, "setifzero[%u]", start);
            bad += CompareArena(what);
        }
        Sprinkle();
    }
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0048d4d0);
        Reseed();
        void* const out = gWork + 0x400;
        void* const ours = nfs::anim::AnimationChannelRecord::CopyKindFromStack(
            reinterpret_cast<nfs::anim::AnimationChannelRecord*>(gWork), out);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork, out);
        bad += CompareWords("copyword ret", &ours, &theirs, sizeof ours);
        bad += CompareArena("copyword mem");
    }
    {
        using Fn = unsigned(void*, int);
        Fn* const original = nfs::OriginalAt<Fn>(0x0083e440);
        static const int kCounters[] = {-2, -1, 0, 1, 7};
        static const int kRaises[] = {0, 1, -1};
        for (unsigned c = 0; c < sizeof kCounters / sizeof kCounters[0]; ++c) {
            for (unsigned r = 0; r < sizeof kRaises / sizeof kRaises[0]; ++r) {
                Reseed();
                At<int>(gWork, 8) = kCounters[c];
                memcpy(gSeed, gWork, sizeof gSeed);
                const unsigned ours =
                    nfs::net::Increment_83e440(gWork, kRaises[r]);
                KeepOurs();
                Reseed();
                const unsigned theirs = original(gWork, kRaises[r]);
                snprintf(what, sizeof what, "inc[%u,%u] ret", c, r);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "inc[%u,%u] mem", c, r);
                bad += CompareArena(what);
            }
        }
        Sprinkle();
    }
    {
        using Fn = int(void*, unsigned, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00836fd0);
        for (unsigned nul = 0; nul < 2; ++nul) {
            Reseed();
            void* const self = nul != 0u ? nullptr : static_cast<void*>(gWork);
            const int ours = nfs::net::SetPair_836fd0(self, 0x11u, 0x22u);
            KeepOurs();
            Reseed();
            const int theirs = original(self, 0x11u, 0x22u);
            snprintf(what, sizeof what, "setpair[%u] ret", nul);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "setpair[%u] mem", nul);
            bad += CompareArena(what);
        }
    }
    {
        using Fn = void* NFS_STDCALL(unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00628cb0);
        static const unsigned kIndices[] = {0u, 1u, 7u, 0xffffu, 0xffffffffu};
        for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
            void* const ours = nfs::frontend::RecordAt_628cb0(nullptr, kIndices[i]);
            void* const theirs = original(kIndices[i]);
            snprintf(what, sizeof what, "record628cb0[%u]", i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    {
        using Fn = void*(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005720b0);
        for (unsigned nul = 0; nul < 2; ++nul) {
            Reseed();
            At<char*>(gWork, 0x40) =
                nul != 0u ? nullptr : reinterpret_cast<char*>(gWork + 0x100);
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::frontend::PayloadOf_5720b0(gWork);
            void* const theirs = original(gWork);
            snprintf(what, sizeof what, "payload[%u]", nul);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }
    {
        using Fn = void(void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00514fb0);
        for (unsigned nul = 0; nul < 2; ++nul) {
            Reseed();
            At<char*>(gWork, 0x2c) = reinterpret_cast<char*>(gWork + 0x400);
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const self = nul != 0u ? nullptr : static_cast<void*>(gWork);
            nfs::frontend::SetField8c_514fb0(self, 0x5a5a5a5au);
            KeepOurs();
            Reseed();
            original(self, 0x5a5a5a5au);
            snprintf(what, sizeof what, "field8c[%u]", nul);
            bad += CompareArena(what);
        }
        Sprinkle();
    }
    return bad;
}

// ----------------------------------------------------- строки и заливки ----

int StringsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    {
        using Fn = unsigned(const unsigned short*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00461160);
        static const unsigned short kEmpty[] = {0};
        static const unsigned short kOne[] = {'a', 0};
        static const unsigned short kFive[] = {'a', 'b', 'c', 'd', 'e', 0};
        const unsigned short* const kTexts[] = {nullptr, kEmpty, kOne, kFive};
        for (unsigned t = 0; t < sizeof kTexts / sizeof kTexts[0]; ++t) {
            const unsigned ours = nfs::str::WideLength(kTexts[t]);
            const unsigned theirs = original(kTexts[t]);
            snprintf(what, sizeof what, "wcslen[%u]", t);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    {
        using Fn = void(short*, const char*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00461220);
        // Байт со старшим битом обязан попасть внутрь: перенос знаковый, и
        // беззнаковый дал бы 0x00E9 вместо 0xFFE9.
        static const char* const kTexts[] = {"", "a", "abcd", "\xe9z"};
        static const unsigned kCounts[] = {0u, 1u, 2u, 3u, 8u};
        for (unsigned t = 0; t < sizeof kTexts / sizeof kTexts[0]; ++t) {
            for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
                Reseed();
                nfs::str::WidenCopyN(
                    reinterpret_cast<short*>(gWork), kTexts[t], kCounts[c]);
                KeepOurs();
                Reseed();
                original(reinterpret_cast<short*>(gWork), kTexts[t],
                         kCounts[c]);
                snprintf(what, sizeof what, "widen[%u,%u]", t, c);
                bad += CompareArena(what);
            }
        }
    }
    {
        using Fn = void*(void*, unsigned, const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00425a80);
        static const unsigned kCounts[] = {0u, 1u, 2u, 5u};
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            for (unsigned nul = 0; nul < 2; ++nul) {
                // Нулевой приёмник берётся только со счётом 0 и 1. Проверка на
                // null в оригинале стоит ВНУТРИ цикла, а курсор двигается
                // независимо от неё: со счётом два оригинал на втором обороте
                // пишет тридцать два байта по адресу 0x20 и падает. Наша
                // реализация повторяет это в точности, повторять падение
                // стенду незачем.
                if (nul != 0u && kCounts[c] > 1u) {
                    continue;
                }
                Reseed();
                void* const out =
                    nul != 0u ? nullptr : static_cast<void*>(gWork);
                const void* const source = gSeed + 0x800;
                void* const ours =
                    nfs::stl::FillRecords_425a80(out, kCounts[c], source);
                KeepOurs();
                Reseed();
                void* const theirs = original(out, kCounts[c], source);
                snprintf(what, sizeof what, "fill32[%u,%u]", c, nul);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                bad += CompareArena(what);
            }
        }
    }
    {
        using Fn = void*(void*, unsigned, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005d54a0);
        static const unsigned kCounts[] = {0u, 1u, 4u};
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            Reseed();
            char* const holder = reinterpret_cast<char*>(gWork + 0x800);
            char* const shared = reinterpret_cast<char*>(gWork + 0x900);
            At<char*>(holder, 0) = shared;
            At<int>(shared, 0) = 1;
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours =
                nfs::stl::FillShared_5d54a0(gWork, kCounts[c], holder);
            KeepOurs();
            Reseed();
            void* const theirs = original(gWork, kCounts[c], holder);
            snprintf(what, sizeof what, "fillshared[%u] ret", c);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "fillshared[%u] mem", c);
            bad += CompareArena(what);
            Sprinkle();
        }
    }
    return bad;
}

// ---------------------------------------------- зависящие от глобальных ----

int GlobalsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    // 0x0056E360: бит 6 слова +0x12C объекта за 0x0091CF90.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0056e360);
        Borrowed holder(0x0091cf90);
        for (unsigned bit = 0; bit < 2; ++bit) {
            Reseed();
            holder.Set(gWork + 0x800);
            At<unsigned>(gWork + 0x800, 0x12c) = bit != 0u ? 0x40u : 0u;
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::frontend::MemberFor_56e360(gWork);
            void* const theirs = original(gWork);
            snprintf(what, sizeof what, "member56e360[%u]", bit);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x00734FE0: пять состояний проходят сразу, остальные зависят от счётчика
    // 0x009B0FA0 и от границы «меньше двух». Отрицательное состояние взято
    // отдельно: сравнения знаковые.
    {
        using Fn = unsigned char NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00734fe0);
        Borrowed counter(0x009b0fa0);
        static const int kStates[] = {-1, 0, 1, 2, 3, 4, 5, 6, 7};
        static const int kCounters[] = {0, 5, 6, 7};
        for (unsigned s = 0; s < sizeof kStates / sizeof kStates[0]; ++s) {
            for (unsigned c = 0; c < sizeof kCounters / sizeof kCounters[0];
                 ++c) {
                Reseed();
                At<int>(gWork, 0x1144) = kStates[s];
                counter.Set(static_cast<unsigned>(kCounters[c]));
                const unsigned char ours =
                    nfs::world::StateAllows_734fe0(gWork);
                const unsigned char theirs = original(gWork);
                snprintf(what, sizeof what, "state[%u,%u]", s, c);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x005DC7D0: «единица и три нуля» — все четыре условия по очереди.
    {
        using Fn = unsigned NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005dc7d0);
        Borrowed holder(0x0091e000);
        for (unsigned shape = 0; shape < 5; ++shape) {
            Reseed();
            holder.Set(gWork + 0x800);
            At<int>(gWork + 0x800, 0x1964) = shape == 0 ? 2 : 1;
            At<unsigned char>(gWork, 0x21) = shape == 1 ? 1u : 0u;
            At<unsigned char>(gWork, 0x1e) = shape == 2 ? 1u : 0u;
            At<unsigned char>(gWork, 0x1d) = shape == 3 ? 1u : 0u;
            memcpy(gSeed, gWork, sizeof gSeed);
            const unsigned ours = nfs::frontend::Idle_5dc7d0(gWork);
            const unsigned theirs = original(gWork);
            snprintf(what, sizeof what, "idle[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x005E1970: шаг курсора до узла, чья маска встречается с фильтром, либо
    // до часового 0x0091DFE4.
    {
        using Fn = void NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005e1970);
        Borrowed sentinel(0x0091dfe4);
        for (unsigned filter = 0; filter < 3; ++filter) {
            Reseed();
            char* const guard = reinterpret_cast<char*>(gWork + 0xf00);
            sentinel.Set(guard);
            char* const nodes[3] = {
                reinterpret_cast<char*>(gWork + 0x200),
                reinterpret_cast<char*>(gWork + 0x300),
                reinterpret_cast<char*>(gWork + 0x400),
            };
            At<char*>(gWork, 0) = reinterpret_cast<char*>(gWork + 0x100);
            At<char*>(gWork + 0x100, 0x24) = nodes[0];
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned short>(nodes[i], 0x18) =
                    static_cast<unsigned short>(1u << i);
                At<char*>(nodes[i], 0x24) = i == 2 ? guard : nodes[i + 1];
            }
            At<unsigned>(gWork, 4) = filter == 0 ? 0u : (1u << (filter - 1));
            memcpy(gSeed, gWork, sizeof gSeed);
            nfs::race::Advance_5e1970(gWork);
            KeepOurs();
            Reseed();
            original(gWork);
            snprintf(what, sizeof what, "advance[%u]", filter);
            bad += CompareArena(what);
        }
        Sprinkle();
    }

    // 0x00701510: счётчик против знакового байта, а потом float против float.
    // NaN обязателен: у оригинала он уходит наружу, и отрицание строгого
    // сравнения увело бы его внутрь.
    {
        using Fn = unsigned char NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00701510);
        static const int kCounts[] = {-3, -1, 0, 4};
        static const int kLimits[] = {-1, 0, 4, 127};
        const float nan = __builtin_nanf("");
        const float kValues[] = {0.0f, 1.0f, -1.0f, nan};
        const float kBounds[] = {0.0f, 1.0f, nan};
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            for (unsigned l = 0; l < sizeof kLimits / sizeof kLimits[0]; ++l) {
                for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0];
                     ++v) {
                    for (unsigned b = 0;
                         b < sizeof kBounds / sizeof kBounds[0]; ++b) {
                        Reseed();
                        char* const settings =
                            reinterpret_cast<char*>(gWork + 0x800);
                        At<char*>(gWork, 0x184) = settings;
                        At<signed char>(settings, 0xb0) =
                            static_cast<signed char>(kLimits[l]);
                        At<float>(settings, 0x94) = kBounds[b];
                        At<int>(gWork, 0x104) = kCounts[c];
                        At<float>(gWork, 0x140) = kValues[v];
                        const unsigned char ours =
                            nfs::audio::SoundAI_IsHighIntensity(gWork);
                        const unsigned char theirs = original(gWork);
                        snprintf(what, sizeof what, "thresh[%u,%u,%u,%u]", c, l,
                                 v, b);
                        bad += CompareWords(what, &ours, &theirs, sizeof ours);
                    }
                }
            }
        }
        Sprinkle();
    }

    // 0x007ED010: запись таблицы за 0x009BB13C.
    {
        using Fn = void*(unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x007ed010);
        Borrowed holder(0x009bb13c);
        Reseed();
        holder.Set(gWork + 0x800);
        At<char*>(gWork + 0x800, 0x98) = reinterpret_cast<char*>(gWork);
        memcpy(gSeed, gWork, sizeof gSeed);
        static const unsigned kIndices[] = {0u, 1u, 0xffu, 0x100u, 0x1ffu,
                                            0xffffffffu};
        for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
            void* const ours = nfs::file::RecordFor_7ed010(kIndices[i]);
            void* const theirs = original(kIndices[i]);
            snprintf(what, sizeof what, "record7ed010[%u]", i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x007696B0: один float в +8 объекта за 0x009B392C.
    {
        using Fn = void(float);
        Fn* const original = nfs::OriginalAt<Fn>(0x007696b0);
        Borrowed holder(0x009b392c);
        const float kValues[] = {0.0f, -0.0f, 1.5f, __builtin_nanf("")};
        for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
            Reseed();
            holder.Set(gWork + 0x800);
            memcpy(gSeed, gWork, sizeof gSeed);
            nfs::world::StoreScalar_7696b0(kValues[v]);
            KeepOurs();
            Reseed();
            original(kValues[v]);
            snprintf(what, sizeof what, "scalar[%u]", v);
            bad += CompareArena(what);
        }
        Sprinkle();
    }

    // 0x00744D40: массив указателей 0x009B37CC длиной 0x009B37D4.
    {
        using Fn = void*(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00744d40);
        Borrowed base(0x009b37cc);
        Borrowed count(0x009b37d4);
        for (unsigned length = 0; length < 4; ++length) {
            Reseed();
            char** const table = reinterpret_cast<char**>(gWork + 0x800);
            for (unsigned i = 0; i < 3; ++i) {
                table[i] = reinterpret_cast<char*>(gWork + 0x100 * (i + 1));
                At<unsigned>(table[i], 0x30) = 0x2000u + i;
            }
            base.Set(table);
            count.Set(length);
            memcpy(gSeed, gWork, sizeof gSeed);
            for (unsigned k = 0; k < 4; ++k) {
                void* const key = reinterpret_cast<void*>(0x2000u + k);
                void* const ours = nfs::world::FindByField30_744d40(key);
                void* const theirs = original(key);
                snprintf(what, sizeof what, "find30[%u,%u]", length, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x00739940: восемьдесят четыре записи по 0xD0 от 0x009B09D8.
    // Проверяются нулевая, средняя, последняя и отсутствующая.
    {
        using Fn = void*(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00739940);
        Borrowed base(0x009b09d8);
        static const int kSlots[] = {0, 1, 0x53, -1};
        for (unsigned s = 0; s < sizeof kSlots / sizeof kSlots[0]; ++s) {
            // 0x54 записей по 0xD0 — почти семнадцать килобайт; они лежат в
            // собственном массиве разбора, а не в памяти образа: оригинал
            // просматривает ВСЕ записи до совпадения, и подсунуть ему хвост
            // .data значило бы стереть чужие глобальные.
            char* const table = reinterpret_cast<char*>(gStage);
            memset(table, 0, sizeof gStage);
            base.Set(table);
            void* const key = reinterpret_cast<void*>(0x3000u);
            if (kSlots[s] >= 0) {
                At<void*>(table + kSlots[s] * 0xd0, 0x50) = key;
            }
            void* const ours = nfs::car::FindStage_739940(key);
            void* const theirs = original(key);
            snprintf(what, sizeof what, "stage[%u]", s);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }

    // 0x00722840: записи по 0x120 от 0x009A3A14, счёт в 0x009A3A18, ключ —
    // ЗНАКОВОЕ слово на +0x8A, поэтому среди ключей есть отрицательный.
    {
        using Fn = void*(int);
        Fn* const original = nfs::OriginalAt<Fn>(0x00722840);
        Borrowed base(0x009a3a14);
        Borrowed count(0x009a3a18);
        static const int kKeys[] = {5, -7, 0x1234, 99};
        for (unsigned length = 0; length < 4; ++length) {
            Reseed();
            char* const table = reinterpret_cast<char*>(gWork + 0x400);
            for (unsigned i = 0; i < 3; ++i) {
                At<short>(table + i * 0x120, 0x8a) =
                    static_cast<short>(kKeys[i]);
            }
            base.Set(table);
            count.Set(length);
            memcpy(gSeed, gWork, sizeof gSeed);
            for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; ++k) {
                void* const ours = nfs::world::FindByCode_722840(kKeys[k]);
                void* const theirs = original(kKeys[k]);
                snprintf(what, sizeof what, "code[%u,%u]", length, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }

    // 0x00766680: первая запись, которая НЕ совпала с кодом и НЕ помечена.
    {
        using Fn = void*(void*, unsigned short);
        Fn* const original = nfs::OriginalAt<Fn>(0x00766680);
        Borrowed base(0x009b38c0);
        for (unsigned shape = 0; shape < 4; ++shape) {
            Reseed();
            char* const table = reinterpret_cast<char*>(gWork + 0x800);
            base.Set(table);
            char* const holder = reinterpret_cast<char*>(gWork);
            At<unsigned char>(holder, 0x10) =
                static_cast<unsigned char>(shape == 0 ? 0u : 3u);
            unsigned short* const list =
                reinterpret_cast<unsigned short*>(holder + 0x12);
            for (unsigned i = 0; i < 3; ++i) {
                list[i] = static_cast<unsigned short>(i);
                char* const entry = table + i * 0x16;
                At<unsigned short>(entry, 8) =
                    static_cast<unsigned short>(shape == 1 ? 0x77u : 0x10u + i);
                At<unsigned char>(entry, 0xa) =
                    static_cast<unsigned char>(shape == 2 ? 1u : 0u);
            }
            memcpy(gSeed, gWork, sizeof gSeed);
            void* const ours = nfs::world::GetAttachedDirectionalSegment(holder, 0x77u);
            void* const theirs = original(holder, 0x77u);
            snprintf(what, sizeof what, "firstoff[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x00405ED0: буферный аллокатор. Заказ, который влезает; заказ, который
    // ровно не влезает; и заказ, который переполняет умножение на 64.
    {
        using Fn = void*(unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00405ed0);
        Borrowed cursor(0x00915f84);
        Borrowed limit(0x00915f88);
        Borrowed flag(0x00915f94);
        Borrowed spill(0x00915f98);
        static const unsigned kCounts[] = {0u, 1u, 4u, 0x10u, 0x04000000u};
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            for (unsigned room = 0; room < 2; ++room) {
                cursor.Set(0x00500000u);
                limit.Set(room != 0u ? 0x00500100u : 0x00600000u);
                flag.Set(0u);
                spill.Set(0x20u);
                void* const ours = nfs::world::Allocate_405ed0(kCounts[c]);
                const unsigned ourCursor = Global<unsigned>(0x00915f84);
                const unsigned ourFlag = Global<unsigned>(0x00915f94);
                const unsigned ourSpill = Global<unsigned>(0x00915f98);

                cursor.Set(0x00500000u);
                limit.Set(room != 0u ? 0x00500100u : 0x00600000u);
                flag.Set(0u);
                spill.Set(0x20u);
                void* const theirs = original(kCounts[c]);
                const unsigned theirCursor = Global<unsigned>(0x00915f84);
                const unsigned theirFlag = Global<unsigned>(0x00915f94);
                const unsigned theirSpill = Global<unsigned>(0x00915f98);

                snprintf(what, sizeof what, "bump[%u,%u] ret", c, room);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "bump[%u,%u] cursor", c, room);
                bad += CompareWords(what, &ourCursor, &theirCursor,
                                    sizeof ourCursor);
                snprintf(what, sizeof what, "bump[%u,%u] flag", c, room);
                bad += CompareWords(what, &ourFlag, &theirFlag, sizeof ourFlag);
                snprintf(what, sizeof what, "bump[%u,%u] spill", c, room);
                bad += CompareWords(what, &ourSpill, &theirSpill,
                                    sizeof ourSpill);
            }
        }
    }
    return bad;
}

// ------------------------------------------------------ таблицы записей ----

int TablesCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    // 0x00576C90 и 0x00576F10 работают одну и ту же таблицу из 63 записей по
    // двенадцать байт, начиная с самого объекта. Особый случай второго
    // ключа — ноль против первого ключа 0xE — заводится отдельной записью.
    {
        using ClearFn = void* NFS_THISCALL(void*, unsigned, unsigned);
        using CountFn = unsigned NFS_THISCALL(void*, unsigned, unsigned);
        ClearFn* const clear = nfs::OriginalAt<ClearFn>(0x00576c90);
        CountFn* const count = nfs::OriginalAt<CountFn>(0x00576f10);

        static const unsigned kPairs[][2] = {
            {1u, 2u}, {1u, 3u}, {0xeu, 0u}, {0xeu, 5u}, {9u, 9u}, {0u, 0u},
        };

        Reseed();
        unsigned* const table = reinterpret_cast<unsigned*>(gWork);
        for (unsigned index = 0; index < 0x3f; ++index) {
            table[index * 3 + 0] = index % 3u == 0u ? 1u : 0xeu;
            table[index * 3 + 1] = index % 4u == 0u ? 2u : 5u;
            table[index * 3 + 2] = index % 5u == 0u ? 0u : 1u;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        for (unsigned p = 0; p < sizeof kPairs / sizeof kPairs[0]; ++p) {
            const unsigned ours =
                nfs::frontend::CountMatches_576f10(gWork, kPairs[p][0],
                                                  kPairs[p][1]);
            const unsigned theirs = count(gWork, kPairs[p][0], kPairs[p][1]);
            snprintf(what, sizeof what, "count[%u]", p);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        for (unsigned p = 0; p < sizeof kPairs / sizeof kPairs[0]; ++p) {
            Reseed();
            void* const ours =
                nfs::frontend::ClearSlot_576c90(gWork, kPairs[p][0],
                                               kPairs[p][1]);
            KeepOurs();
            Reseed();
            void* const theirs = clear(gWork, kPairs[p][0], kPairs[p][1]);
            snprintf(what, sizeof what, "clearslot[%u] ret", p);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "clearslot[%u] mem", p);
            bad += CompareArena(what);
        }
        Sprinkle();
    }

    // 0x00739730. Список коротких индексов за 0x009B09D4; первый поиск идёт по
    // ВТОРОМУ аргументу, второй — по первому. Отдельно берётся совпадение с
    // ПОСЛЕДНИМ элементом: оригинал считает его неудачей, и это надо увидеть.
    {
        using Fn = void* NFS_THISCALL(void*, void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00739730);
        Borrowed owner(0x009b09d4);

        for (unsigned shape = 0; shape < 6; ++shape) {
            Reseed();
            char* const holder = reinterpret_cast<char*>(gWork + 0x800);
            owner.Set(holder);
            short* const list = reinterpret_cast<short*>(gWork + 0x900);
            char* const records = reinterpret_cast<char*>(gWork + 0xa00);
            At<char*>(holder, 0x14) = reinterpret_cast<char*>(list);
            At<char*>(holder, 0x1c) = records;

            const unsigned slot = 0u;
            At<unsigned short>(gWork, 0xa) =
                shape == 5 ? 0xffffu : static_cast<unsigned short>(slot);
            list[0] = 3;
            list[1] = 0;
            list[2] = 1;
            list[3] = 2;
            for (unsigned i = 0; i < 3; ++i) {
                At<unsigned>(records + i * 8, 0) = 0x4000u + i;
            }
            memcpy(gSeed, gWork, sizeof gSeed);

            void* second = nullptr;
            if (shape == 1) { second = records + 0 * 8; }
            if (shape == 2) { second = records + 1 * 8; }
            if (shape == 3) { second = records + 2 * 8; }  // последний
            if (shape == 4) { second = reinterpret_cast<void*>(0x777u); }
            void* const first = shape == 0
                                    ? nullptr
                                    : reinterpret_cast<void*>(0x4002u);
            void* const ours =
                nfs::car::Lookup_739730(gWork, first, second);
            void* const theirs = original(gWork, first, second);
            snprintf(what, sizeof what, "lookup739730[%u]", shape);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
        Sprinkle();
    }

    // 0x007AECA0. Обе половины ветвления по байту +0x1C ключа и обе половины
    // сравнения — расхождение в первом поле и во втором.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x007aeca0);
        for (unsigned wide = 0; wide < 2; ++wide) {
            for (unsigned wanted = 0; wanted < 4; ++wanted) {
                Reseed();
                char* const self = reinterpret_cast<char*>(gWork);
                char* const key = reinterpret_cast<char*>(gWork + 0x100);
                At<unsigned char>(key, 0x1c) =
                    static_cast<unsigned char>(wide);
                At<unsigned>(key, 0x18) = 0x50u;
                At<unsigned>(key, 0x14) = 0x51u;
                At<unsigned>(key, 0x0c) = 0x52u;
                At<unsigned>(key, 0x10) = 0x53u;

                char* const nodes[3] = {
                    reinterpret_cast<char*>(gWork + 0x200),
                    reinterpret_cast<char*>(gWork + 0x300),
                    reinterpret_cast<char*>(gWork + 0x400),
                };
                char* const records[3] = {
                    reinterpret_cast<char*>(gWork + 0x500),
                    reinterpret_cast<char*>(gWork + 0x600),
                    reinterpret_cast<char*>(gWork + 0x700),
                };
                At<char*>(self, 0x1b4) = nodes[0] + 4;
                for (unsigned i = 0; i < 3; ++i) {
                    At<char*>(nodes[i], 0xc) = records[i];
                    At<char*>(nodes[i], 4) =
                        i == 2 ? self + 0x1b4 : nodes[i + 1] + 4;
                    // Совпадает только запись `wanted`; у остальных первое поле
                    // пары другое, а у соседней — только второе.
                    const bool hit = i == wanted;
                    At<unsigned>(records[i], 0x18) = hit ? 0x50u : 0x99u;
                    At<unsigned>(records[i], 0x14) = hit ? 0x51u : 0x51u;
                    At<unsigned>(records[i], 0x0c) = hit ? 0x52u : 0x98u;
                    At<unsigned>(records[i], 0x10) = hit ? 0x53u : 0x53u;
                    if (i == 1 && wanted == 3) {
                        At<unsigned>(records[i], 0x18) = 0x50u;
                        At<unsigned>(records[i], 0x14) = 0x77u;
                        At<unsigned>(records[i], 0x0c) = 0x52u;
                        At<unsigned>(records[i], 0x10) = 0x77u;
                    }
                }
                memcpy(gSeed, gWork, sizeof gSeed);
                void* const ours = nfs::frontend::FindNode_7aeca0(self, key);
                void* const theirs = original(self, key);
                snprintf(what, sizeof what, "findnode[%u,%u]", wide, wanted);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
        Sprinkle();
    }
    return bad;
}

// -------------------------------------------------------------- команды ----

int CommandsCase() {
    int bad = 0;
    char what[64];
    Sprinkle();

    Borrowed table0(0x009c2954);
    Borrowed table1(0x009c2958);
    Borrowed table2(0x009c295c);
    Borrowed table3(0x009c2960);
    Borrowed current(0x009c2964);

    for (unsigned shape = 0; shape < 4; ++shape) {
        Reseed();
        char* const owners[4] = {
            reinterpret_cast<char*>(gWork + 0x000),
            reinterpret_cast<char*>(gWork + 0x100),
            reinterpret_cast<char*>(gWork + 0x200),
            reinterpret_cast<char*>(gWork + 0x300),
        };
        table0.Set(shape == 0 ? nullptr : owners[0]);
        table1.Set(owners[1]);
        table2.Set(owners[2]);
        table3.Set(owners[3]);
        for (unsigned i = 0; i < 4; ++i) {
            At<unsigned>(owners[i], 0x14) = 0x8f000000u | (0x11u << i);
            At<char*>(owners[i], 0x18) =
                shape == 1 && i == 1 ? nullptr
                                     : reinterpret_cast<char*>(gWork + 0x800);
            At<char*>(owners[i], 0x34) = reinterpret_cast<char*>(gWork + 0x900);
            for (unsigned slot = 0; slot < 0x18; ++slot) {
                At<unsigned>(owners[i], 0x40u + slot * 4u) =
                    0x6000u + i * 0x100u + slot;
            }
        }
        At<unsigned char>(gWork + 0x800, 0xd) = 4u;
        for (unsigned i = 0; i < 8; ++i) {
            At<unsigned>(gWork + 0x900, i * 4u) = i * 3u;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        static const unsigned kKeys[] = {
            0u, 0x81000001u, 0x8f0f0000u, 0x0f000001u, 0x80000001u,
            0x8f000000u, 0xffffffffu,
        };
        for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; ++k) {
            using FindFn = void*(unsigned);
            FindFn* const find = nfs::OriginalAt<FindFn>(0x0082caa0);
            void* const ours = nfs::audio::FindCommand_82caa0(kKeys[k]);
            void* const theirs = find(kKeys[k]);
            snprintf(what, sizeof what, "command[%u,%u]", shape, k);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }

        using ActivateFn = unsigned(int, unsigned);
        ActivateFn* const activate = nfs::OriginalAt<ActivateFn>(0x0082e390);
        static const int kIndices[] = {-1, 0, 1, 3, 4};
        for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
            for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; ++k) {
                current.Set(0u);
                const unsigned ours =
                    nfs::audio::ActivateTable_82e390(kIndices[i], kKeys[k]);
                const unsigned ourCurrent = Global<unsigned>(0x009c2964);
                current.Set(0u);
                const unsigned theirs = activate(kIndices[i], kKeys[k]);
                const unsigned theirCurrent = Global<unsigned>(0x009c2964);
                snprintf(what, sizeof what, "activate[%u,%u,%u]", shape, i, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "activate[%u,%u,%u] cur", shape, i,
                         k);
                bad += CompareWords(what, &ourCurrent, &theirCurrent,
                                    sizeof ourCurrent);
            }
        }

        using SlotFn = void*(int);
        SlotFn* const slotOf = nfs::OriginalAt<SlotFn>(0x008293c0);
        current.Set(owners[2]);
        static const int kSlots[] = {-1, 0, 1, 3, 4, 100};
        for (unsigned s = 0; s < sizeof kSlots / sizeof kSlots[0]; ++s) {
            void* const ours = nfs::audio::SlotOf_8293c0(kSlots[s]);
            void* const theirs = slotOf(kSlots[s]);
            snprintf(what, sizeof what, "slotof[%u,%u]", shape, s);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

// ----------------------------------------------- поиск по float-ключу ----

int LookupByKeyCase() {
    using Fn = void*(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00607cb0);

    int bad = 0;
    char what[64];
    Sprinkle();

    // Ключи. Внутри диапазона прямого доступа; ниже и выше него; и такие,
    // которые во float уже не помещаются точно — на них расходятся два
    // округления, которыми оригинал пользуется одновременно (одно идёт в
    // сравнение, другое в хеш).
    static const int kKeys[] = {
        -1,        0,          1,          2,          3,
        4,         100,        0x1000001,  0x7fffffff, -0x7fffffff,
        0x800001,  0x1000003,
    };
    // Ширина идёт в делитель как ((1 << (w & 31)) - 1) | 1, поэтому 8 даёт 255
    // корзин, а 31 — два миллиарда: столько памяти не отвести, и такие ширины
    // сюда не берутся. 32 и 33 берутся: у них w & 31 равно 0 и 1, делитель
    // вырождается в единицу и в единицу же, и это отдельная ветка.
    static const unsigned kWidths[] = {0u, 1u, 3u, 5u, 8u, 32u, 33u};

    for (unsigned w = 0; w < sizeof kWidths / sizeof kWidths[0]; ++w) {
        Reseed();
        char* const self = reinterpret_cast<char*>(gWork);
        At<unsigned char>(self, 7) = static_cast<unsigned char>(kWidths[w]);
        At<int>(self, 0x1c) = 3;
        At<char*>(self, 0xc) = reinterpret_cast<char*>(gWork + 0x100);
        At<char*>(self, 0x10) = reinterpret_cast<char*>(gBuckets);

        // Каждая корзина — узел с тегом 3 и своим float, замкнутый на второй
        // узел с тегом 2; так проверяются и попадание, и отказ по тегу, и шаг
        // по цепочке. Ни одна цепочка не начинается пустой: первый узел
        // оригинал читает без проверки.
        char* const spare = reinterpret_cast<char*>(gWork + 0xc00);
        At<int>(spare, 0) = 2;
        At<char*>(spare, 0x10) = nullptr;
        for (unsigned bucket = 0; bucket < 0x100u; ++bucket) {
            char* const node =
                reinterpret_cast<char*>(gBuckets + bucket * 20u);
            At<int>(node, 0) = static_cast<int>(bucket % 2u == 0u ? 3u : 2u);
            At<float>(node, 4) = static_cast<float>(static_cast<int>(bucket));
            At<char*>(node, 0x10) = spare;
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; ++k) {
            void* const ours = nfs::lua::Lookup_607cb0(self, kKeys[k]);
            void* const theirs = original(self, kKeys[k]);
            snprintf(what, sizeof what, "keyed[%u,%u]", w, k);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007c8f30, "64-битные сдвиги партии 16", ShiftsCase);
NFS_DIFF_CASE(0x007c9470, "Strncmp_7c9470", StrncmpCase);
NFS_DIFF_CASE(0x007ecfec, "StoreString_7ecfec", StoreStringCase);
NFS_DIFF_CASE(0x00401930, "SquaredDistance_401930", SquaredDistanceCase);
NFS_DIFF_CASE(0x0083fa70, "ByteSwap_83fa70", ByteSwapCase);
NFS_DIFF_CASE(0x0078a310, "WriteBits_78a310", WriteBitsCase);
NFS_DIFF_CASE(0x005ad440, "списки партии 16", ListsCase);
NFS_DIFF_CASE(0x00588120, "аксессоры партии 16", AccessorsCase);
NFS_DIFF_CASE(0x00461160, "строки и заливки партии 16", StringsCase);
NFS_DIFF_CASE(0x0056e360, "глобальные партии 16", GlobalsCase);
NFS_DIFF_CASE(0x00576c90, "таблицы партии 16", TablesCase);
NFS_DIFF_CASE(0x0082caa0, "команды партии 16", CommandsCase);
NFS_DIFF_CASE(0x00607cb0, "Lookup_607cb0", LookupByKeyCase);
