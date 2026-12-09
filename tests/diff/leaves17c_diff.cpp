#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/containers/key_heap_ordering.h"
#include "game/runtime/floating_point/double_classification.h"
#include "game/runtime/floating_point/double_exponent.h"
#include "game/runtime/floating_point/exception_policy.h"
#include "game/runtime/unsigned_division.h"
#include "game/stl/algorithms/fillrecords.h"

// Разборы третьего блока семнадцатой партии. Инструменты повторяют
// leaves17a_diff.cpp: каждый файл партии самостоятелен, потому что арена и
// заимствованные слова образа у них разные.

namespace nfs::audio {
unsigned char Contains_709d00(void* key, int group);
}  // namespace nfs::audio

namespace nfs::world {
int NFS_THISCALL ClearFlags_722b30(void* self);
void NFS_THISCALL TrackStreamer_ClearStreamingPositions(void* self);
unsigned CountNodes_727170(const void* key, const void* tag);
int AmIinATunnel(const void* owner, int strict);
void* NFS_THISCALL Lookup10c98090_74d0d0(const void* self);
void* NFS_STDCALL WRoadNetwork_GetSegmentProfile(const unsigned short* codes, unsigned index);
unsigned char NFS_THISCALL WRoadNetwork_GetSegmentProfiles(void* /*self*/, const void* pair, void** out);
int NFS_THISCALL WRoadProfile_GetNumTrafficLanes(const void* self, unsigned char flag);
void* NFS_THISCALL WGridNode_iterator_GetIndPtr(void* self);
}  // namespace nfs::world

namespace nfs::frontend {
void* NFS_THISCALL Lookup_739860(const void* self);
void* NFS_THISCALL ElementAt_747c00(void* self, int index);
void* NFS_THISCALL LookupEbb03e66_74d070(const void* self);
void* NFS_THISCALL CopyInto_7a9e60(void* self, const void* source);
void* NFS_THISCALL FindByKey_7aeb90(void* self, const void* key);
}  // namespace nfs::frontend

namespace nfs::race {
unsigned NFS_THISCALL WRoadNetwork_ResetBarriers(void* /*self*/);
}  // namespace nfs::race

namespace nfs::ai {
bool NFS_THISCALL WRoadNav_IsSegmentInCookieTrail(const void* self, int wanted,
                                  unsigned char flag);
}  // namespace nfs::ai

namespace nfs::net {
int Compare_78b8b0(void* unused1, void* unused2, const int* left,
                   const int* right);
int NFS_THISCALL SumGroup_791b00(const void* self, int group);
}  // namespace nfs::net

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


// Куча из БЕЗЗНАКОВЫХ слов: сравнение элементов у обеих копий `jae`, а
// сравнение индексов -- `jl`/`jge`, знаковое. Затравка нарочно смешивает
// 0x80000000 и 0xFFFFFFFF с маленькими числами: знаковое сравнение элементов
// разложило бы их в другом порядке на первом же витке.
//
// Длины подобраны под все три выхода первой фазы: 0 и 1 не входят в цикл,
// 2 попадает в ветку `jne` (child == bottom) сразу, 6 доходит до неё из цикла,
// 16 гоняет и подъём -- (hole - 1) / 2 с усечением к нулю, а не сдвигом.
int AdjustHeapCase() {
    using Fn = void(unsigned*, int, int, unsigned);
    Fn* const sgi = nfs::OriginalAt<Fn>(0x007096a0);
    Fn* const crt = nfs::OriginalAt<Fn>(0x00709870);

    static const unsigned kHeap[16] = {
        0x80000000u, 0xffffffffu, 1u,          0x7fffffffu,
        0u,          9u,          0x80000001u, 3u,
        0xfffffffeu, 2u,          0x7ffffffeu, 5u,
        4u,          6u,          8u,          7u,
    };
    static const int kLengths[] = {0, 1, 2, 3, 6, 8, 15, 16};
    static const int kHoles[] = {0, 1, 2, 3, 7, 14, 15};
    static const unsigned kValues[] = {0u,          1u, 0x7fffffffu,
                                       0x80000000u, 0xffffffffu, 5u};

    Sprinkle();
    Reseed();
    memcpy(gWork + 0x100, kHeap, sizeof kHeap);
    memcpy(gSeed, gWork, sizeof gSeed);

    unsigned* const heap = reinterpret_cast<unsigned*>(gWork + 0x100);

    int bad = 0;
    char what[64];
    for (unsigned l = 0; l < sizeof kLengths / sizeof kLengths[0]; ++l) {
        for (unsigned h = 0; h < sizeof kHoles / sizeof kHoles[0]; ++h) {
            for (unsigned v = 0; v < sizeof kValues / sizeof kValues[0]; ++v) {
                Reseed();
                nfs::containers::KeyHeapOrdering::RestoreRequestWords(
                    heap, kHoles[h], kLengths[l], kValues[v]);
                KeepOurs();
                Reseed();
                sgi(heap, kHoles[h], kLengths[l], kValues[v]);
                snprintf(what, sizeof what, "heap7096a0[%u,%u,%u]", l, h, v);
                bad += CompareArena(what);

                Reseed();
                nfs::containers::KeyHeapOrdering::RestorePursuitWords(
                    heap, kHoles[h], kLengths[l], kValues[v]);
                KeepOurs();
                Reseed();
                crt(heap, kHoles[h], kLengths[l], kValues[v]);
                snprintf(what, sizeof what, "heap709870[%u,%u,%u]", l, h, v);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x007096a0, "AdjustHeap_7096a0 и AdjustHeap_709870",
              AdjustHeapCase);

// Пять векторов по двадцать байт от 0x00993398, каждый -- пара begin/end.
// Группа 4 значит «обойти 0..3», любая другая -- только себя, включая
// отрицательную, которая уходит за начало таблицы; это арифметика оригинала и
// разбор её именно поэтому и гоняет. Соседей слева и справа разбор гасит нулём:
// тогда оригинал их пропускает по `je 0x709d5e`, а не разыменовывает мусор,
// который в bss оказался бы у него под рукой.
//
// Элементы вектора -- указатели на объекты, ключ лежит в объекте на +8.
// Нулевой ключ ничем не выделен: у одного из объектов на +8 стоит ноль, и
// вызов с nullptr обязан его найти.
int Contains709d00Case() {
    using Fn = unsigned char(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00709d00);

    Borrowed before(0x00993384);
    Borrowed begin0(0x00993398), end0(0x0099339c);
    Borrowed begin1(0x009933ac), end1(0x009933b0);
    Borrowed begin2(0x009933c0), end2(0x009933c4);
    Borrowed begin3(0x009933d4), end3(0x009933d8);
    Borrowed after(0x009933fc);

    Borrowed* const begins[4] = {&begin0, &begin1, &begin2, &begin3};
    Borrowed* const ends[4] = {&end0, &end1, &end2, &end3};

    static const int kGroups[] = {-1, 0, 1, 2, 3, 4, 5};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned shape = 0; shape < 3; ++shape) {
        Reseed();
        before.Set(0u);
        after.Set(0u);

        // Объекты: шестнадцать штук по 0x20, ключ на +8. Двенадцатый ключ --
        // ноль, чтобы вызов с nullptr не выглядел особенным случаем.
        for (unsigned j = 0; j < 16u; ++j) {
            void* const object = gWork + 0x800 + j * 0x20u;
            At<unsigned>(object, 8) = (j == 12u) ? 0u : (0x51000000u + j);
        }
        // Векторы: по три указателя в каждом.
        for (unsigned i = 0; i < 4u; ++i) {
            void** const vector =
                reinterpret_cast<void**>(gWork + 0x100 + i * 0x40u);
            for (unsigned k = 0; k < 3u; ++k) {
                vector[k] = gWork + 0x800 + (i * 4u + k) * 0x20u;
            }
            if (shape == 1 && i == 1) {
                begins[i]->Set(0u);            // вектора нет вовсе
                ends[i]->Set(0u);
            } else if (shape == 2 && i == 2) {
                begins[i]->Set(vector);        // begin == end, вектор пуст
                ends[i]->Set(vector);
            } else {
                begins[i]->Set(vector);
                ends[i]->Set(vector + 3);
            }
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        // Ключ объекта j -- 0x51000000 + j, кроме двенадцатого: у него ноль.
        // Вектор i держит объекты i*4 .. i*4+2.
        void* const kKeys[] = {
            nullptr,                                    // совпадёт с двенадцатым
            reinterpret_cast<void*>(0x51000000u),       // вектор 0, первый
            reinterpret_cast<void*>(0x51000002u),       // вектор 0, последний
            reinterpret_cast<void*>(0x51000004u),       // вектор 1, первый
            reinterpret_cast<void*>(0x5100000au),       // вектор 2, последний
            reinterpret_cast<void*>(0x5100000du),       // вектор 3, середина
            reinterpret_cast<void*>(0x51000003u),       // объект есть, в векторе нет
            reinterpret_cast<void*>(0xdeadbeefu),       // нет вовсе
        };

        for (unsigned g = 0; g < sizeof kGroups / sizeof kGroups[0]; ++g) {
            for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; ++k) {
                const unsigned char ours =
                    nfs::audio::Contains_709d00(kKeys[k], kGroups[g]);
                const unsigned char theirs = original(kKeys[k], kGroups[g]);
                snprintf(what, sizeof what, "contains709d00[%u,%u,%u]", shape,
                         g, k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00709d00, "Contains_709d00", Contains709d00Case);

// Две подмены, которые только пишут в объект.
//
// 0x00722B30: база (+0x488) и счёт (+0x484) читаются заново каждый виток;
// счёт сравнивается `jle`, поэтому ноль и отрицательное не пишут ничего, а
// ответ -- индекс, на котором цикл остановился.
//
// 0x00723920: четыре байта в двух местах. Ответа у нашего тела нет (`void`),
// оригинал же оставляет в eax старые старшие три байта -- это вопрос
// `make regs`, здесь сравнивается только память.
int ClearCase() {
    using FlagsFn = int NFS_THISCALL(void*);
    using BytesFn = void NFS_THISCALL(void*);
    FlagsFn* const flags = nfs::OriginalAt<FlagsFn>(0x00722b30);
    BytesFn* const bytes = nfs::OriginalAt<BytesFn>(0x00723920);

    static const int kCounts[] = {-1, 0, 1, 2, 5};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
        Reseed();
        At<int>(gWork, 0x484) = kCounts[c];
        At<char*>(gWork, 0x488) = reinterpret_cast<char*>(gWork + 0x1000);
        memcpy(gSeed, gWork, sizeof gSeed);

        Reseed();
        const int ours = nfs::world::ClearFlags_722b30(gWork);
        KeepOurs();
        Reseed();
        const int theirs = flags(gWork);
        snprintf(what, sizeof what, "clearflags[%u] ret", c);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "clearflags[%u] mem", c);
        bad += CompareArena(what);
    }

    Reseed();
    nfs::world::TrackStreamer_ClearStreamingPositions(gWork);
    KeepOurs();
    Reseed();
    bytes(gWork);
    bad += CompareArena("clearbytes mem");

    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00722b30, "ClearFlags_722b30 и TrackStreamer_ClearStreamingPositions", ClearCase);

// Кольцевой список, часовой которого -- адрес его же головного слова,
// 0x009AA494: `81 f9 94 a4 9a 00` сравнивает с адресом, а не с тем, что по
// нему лежит. Пустое кольцо -- голова равна часовому, и оригинал в этом случае
// даже esi не кладёт.
//
// Разбор гоняет три условия по отдельности: совпадение тега на +8, нулевой
// ключ (тогда +0x24 не смотрят вовсе) и совпадение ключа на +0x24.
int CountNodes727170Case() {
    using Fn = unsigned(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00727170);

    Borrowed head(0x009aa494);
    void* const sentinel = reinterpret_cast<void*>(0x009aa494u);

    static const unsigned kTags[] = {0x11u, 0x22u, 0x11u, 0x33u, 0x11u};
    static const unsigned kKeys[] = {0x70u, 0x70u, 0x71u, 0x70u, 0x70u};

    void* const probeTags[] = {
        reinterpret_cast<void*>(0x11u), reinterpret_cast<void*>(0x22u),
        reinterpret_cast<void*>(0x33u), reinterpret_cast<void*>(0x44u),
        nullptr,
    };
    void* const probeKeys[] = {
        nullptr, reinterpret_cast<void*>(0x70u),
        reinterpret_cast<void*>(0x71u), reinterpret_cast<void*>(0x99u),
    };

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned length = 0; length <= 5u; ++length) {
        Reseed();
        char* const nodes[5] = {
            reinterpret_cast<char*>(gWork + 0x200),
            reinterpret_cast<char*>(gWork + 0x300),
            reinterpret_cast<char*>(gWork + 0x400),
            reinterpret_cast<char*>(gWork + 0x500),
            reinterpret_cast<char*>(gWork + 0x600),
        };
        for (unsigned n = 0; n < length; ++n) {
            At<void*>(nodes[n], 0) =
                (n + 1u < length) ? static_cast<void*>(nodes[n + 1]) : sentinel;
            At<unsigned>(nodes[n], 8) = kTags[n];
            At<unsigned>(nodes[n], 0x24) = kKeys[n];
        }
        head.Set(length == 0u ? sentinel : static_cast<void*>(nodes[0]));
        memcpy(gSeed, gWork, sizeof gSeed);

        for (unsigned t = 0; t < sizeof probeTags / sizeof probeTags[0]; ++t) {
            for (unsigned k = 0; k < sizeof probeKeys / sizeof probeKeys[0];
                 ++k) {
                const unsigned ours =
                    nfs::world::CountNodes_727170(probeKeys[k], probeTags[t]);
                const unsigned theirs = original(probeKeys[k], probeTags[t]);
                snprintf(what, sizeof what, "count727170[%u,%u,%u]", length, t,
                         k);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00727170, "CountNodes_727170", CountNodes727170Case);

// 0x009B09C4 держит АДРЕС таблицы, а не таблицу: `mov ecx,ds:0x9b09c4` и
// следом `mov eax,[ecx+eax*4]`. Индекс -- беззнаковый байт на +7 объекта,
// поэтому таблица обязана быть на все 256 слов; разбор кладёт её в арену
// целиком и берёт индексы с обоих концов и через границу знака.
int Lookup739860Case() {
    using Fn = void* NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00739860);

    Borrowed table(0x009b09c4);

    static const unsigned char kIndices[] = {0u, 1u, 0x7fu, 0x80u, 0xfeu,
                                             0xffu};

    int bad = 0;
    char what[64];
    Sprinkle();
    Reseed();
    unsigned* const slots = reinterpret_cast<unsigned*>(gWork + 0x1000);
    for (unsigned i = 0; i < 256u; ++i) {
        slots[i] = 0x62000000u + i;
    }
    slots[0] = 0u;   // ответ «ноль» ничем не выделен: это просто слово таблицы
    table.Set(slots);
    memcpy(gSeed, gWork, sizeof gSeed);

    for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
        At<unsigned char>(gWork, 7) = kIndices[i];
        memcpy(gSeed, gWork, sizeof gSeed);
        void* const ours = nfs::frontend::Lookup_739860(gWork);
        void* const theirs = original(gWork);
        snprintf(what, sizeof what, "lookup739860[%u]", i);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00739860, "Lookup_739860", Lookup739860Case);

// Три выхода, и отвечают они разным. С нулевым вторым аргументом оригинал
// отдаёт СЫРОЕ слово с +0x23C (`8b 80 3c 02 00 00` и сразу `ret`), а не 0/1 --
// поэтому среди подставленных значений есть такое, у которого младший байт
// нулевой, а само оно нет: 0x0000FF00 отличит «сырое» от «свелось к единице».
int Query73cfe0Case() {
    using Fn = int(const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x0073cfe0);

    static const int kStrict[] = {0, 1, -1, 0x7fffffff,
                                  static_cast<int>(0x80000000u)};
    static const unsigned kFirst[] = {0u, 1u, 0x0000ff00u, 0xffffffffu};
    static const unsigned kSecond[] = {0u, 1u, 0x80000000u};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned inner = 0; inner < 2u; ++inner) {
        for (unsigned f = 0; f < sizeof kFirst / sizeof kFirst[0]; ++f) {
            for (unsigned s = 0; s < sizeof kSecond / sizeof kSecond[0]; ++s) {
                Reseed();
                At<void*>(gWork, 0x68) =
                    inner == 0u ? nullptr : static_cast<void*>(gWork + 0x400);
                At<unsigned>(gWork + 0x400, 0x23c) = kFirst[f];
                At<unsigned>(gWork + 0x400, 0x240) = kSecond[s];
                memcpy(gSeed, gWork, sizeof gSeed);

                for (unsigned t = 0; t < sizeof kStrict / sizeof kStrict[0];
                     ++t) {
                    const int ours =
                        nfs::world::AmIinATunnel(gWork, kStrict[t]);
                    const int theirs = original(gWork, kStrict[t]);
                    snprintf(what, sizeof what, "query73cfe0[%u,%u,%u,%u]",
                             inner, f, s, t);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x0073cfe0, "AmIinATunnel", Query73cfe0Case);

// Кольцо блоков, замкнутое на сам объект: у каждого узла счёт на +0x38 и
// массив четырнадцатибайтовых элементов на +0x34. Индекс отрицательный
// отбивается сразу (`jl`), а великий обходит кольцо целиком и выходит нулём.
//
// Пустой узел (счёт 0) в кольце оставлен нарочно: `sub eax,esi` на нуле не
// двигает индекс, и кольцо всё равно обязано закончиться.
int ElementAt747c00Case() {
    using Fn = void* NFS_THISCALL(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00747c00);

    static const int kIndices[] = {-1,
                                   static_cast<int>(0x80000000u),
                                   0,
                                   1,
                                   2,
                                   4,
                                   5,
                                   100,
                                   0x7fffffff};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned shape = 0; shape < 3u; ++shape) {
        Reseed();
        char* const nodes[3] = {
            reinterpret_cast<char*>(gWork + 0x200),
            reinterpret_cast<char*>(gWork + 0x300),
            reinterpret_cast<char*>(gWork + 0x400),
        };
        static const int kCounts[3] = {2, 0, 3};
        if (shape == 0u) {
            At<void*>(gWork, 0) = gWork;              // кольцо пустое
        } else {
            const unsigned length = (shape == 1u) ? 1u : 3u;
            At<void*>(gWork, 0) = nodes[0];
            for (unsigned n = 0; n < length; ++n) {
                At<void*>(nodes[n], 0) = (n + 1u < length)
                                             ? static_cast<void*>(nodes[n + 1])
                                             : static_cast<void*>(gWork);
                At<int>(nodes[n], 0x38) = kCounts[n];
                At<char*>(nodes[n], 0x34) =
                    reinterpret_cast<char*>(gWork + 0x600 + n * 0x80u);
            }
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        for (unsigned i = 0; i < sizeof kIndices / sizeof kIndices[0]; ++i) {
            void* const ours = nfs::frontend::ElementAt_747c00(gWork,
                                                              kIndices[i]);
            void* const theirs = original(gWork, kIndices[i]);
            snprintf(what, sizeof what, "elementat[%u,%u]", shape, i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00747c00, "ElementAt_747c00", ElementAt747c00Case);

// Слово-слот на +0xA объекта выбирает короткий список из +0x14 объекта за
// 0x009B09D4: первое слово списка -- его длина (ЗНАКОВАЯ, `movsx`), дальше
// идут индексы восьмибайтовых записей за +0x1C. Ищется запись, у которой в
// первом слове стоит константа: 0xEBB03E66 у одной копии и 0x10C98090 у другой.
//
// Разбор зовёт обе функции при обеих константах в таблице -- перепутанная
// константа тогда видна сразу, а не в игре.
//
// Ветку `test eax,eax; je` после совпадения разбор не гоняет: она достижима,
// только когда и таблица записей, и индекс нулевые, а ключ читается ДО неё --
// падают обе стороны одинаково.
int Lookup74d0x0Case() {
    using Fn = void* NFS_THISCALL(const void*);
    Fn* const first = nfs::OriginalAt<Fn>(0x0074d070);
    Fn* const second = nfs::OriginalAt<Fn>(0x0074d0d0);

    Borrowed owner(0x009b09d4);

    static const unsigned kMarks[] = {0xebb03e66u, 0x10c98090u, 0x00000001u};
    static const unsigned short kSlots[] = {0u, 4u, 0xffffu};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned length = 0; length < 4u; ++length) {      // 0 -- «список пуст»
        for (unsigned place = 0; place < 4u; ++place) {     // 3 -- «нет совпадения»
            for (unsigned m = 0; m < sizeof kMarks / sizeof kMarks[0]; ++m) {
                Reseed();
                char* const holder = reinterpret_cast<char*>(gWork + 0x800);
                short* const lists =
                    reinterpret_cast<short*>(gWork + 0x900);
                char* const records = reinterpret_cast<char*>(gWork + 0xa00);
                At<char*>(holder, 0x14) = reinterpret_cast<char*>(lists);
                At<char*>(holder, 0x1c) = records;
                owner.Set(holder);

                // Список по слоту 0 -- длина и три индекса; по слоту 4 --
                // отрицательная длина, чтобы `jle` сработало не только на нуле.
                lists[0] = static_cast<short>(length);
                lists[1] = 2;
                lists[2] = 5;
                lists[3] = 9;
                lists[4] = -3;

                for (unsigned r = 0; r < 16u; ++r) {
                    At<unsigned>(records + r * 8, 0) = 0x00c0ffeeu + r;
                    At<unsigned>(records + r * 8, 4) = 0x63000000u + r;
                }
                if (place < 3u && place < length) {
                    const int index = lists[1 + place];
                    At<unsigned>(records + index * 8, 0) = kMarks[m];
                }
                memcpy(gSeed, gWork, sizeof gSeed);

                for (unsigned s = 0; s < sizeof kSlots / sizeof kSlots[0];
                     ++s) {
                    At<unsigned short>(gWork, 0xa) = kSlots[s];
                    memcpy(gSeed, gWork, sizeof gSeed);

                    void* ours = nfs::frontend::LookupEbb03e66_74d070(gWork);
                    void* theirs = first(gWork);
                    snprintf(what, sizeof what, "l74d070[%u,%u,%u,%u]", length,
                             place, m, s);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);

                    ours = nfs::world::Lookup10c98090_74d0d0(gWork);
                    theirs = second(gWork);
                    snprintf(what, sizeof what, "l74d0d0[%u,%u,%u,%u]", length,
                             place, m, s);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x0074d070, "LookupEbb03e66_74d070 и Lookup10c98090_74d0d0",
              Lookup74d0x0Case);

// Счёт (0x009B3874, БЕЗЗНАКОВЫЙ -- `jbe`/`jb`) и база (0x009B38C0) читаются
// заново каждый виток; шаг записи 0x16, гасятся биты 4 и 5 байта на +0x0B.
// Ответ -- счёт, на котором цикл остановился, и он же -- ответ пустой таблицы.
int ClearBits7653b0Case() {
    using Fn = unsigned();
    Fn* const original = nfs::OriginalAt<Fn>(0x007653b0);

    Borrowed count(0x009b3874);
    Borrowed base(0x009b38c0);

    static const unsigned kCounts[] = {0u, 1u, 2u, 5u};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
        Reseed();
        base.Set(gWork + 0x100);
        count.Set(kCounts[c]);
        // Байты на +0x0B нарочно разные: 0xFF, 0x00, 0x30 и 0xCF -- гашение
        // видно и там, где биты стояли, и там, где их не было.
        for (unsigned i = 0; i < 8u; ++i) {
            At<unsigned char>(gWork + 0x100, i * 0x16u + 0x0bu) =
                static_cast<unsigned char>(0xffu - i * 0x33u);
        }
        memcpy(gSeed, gWork, sizeof gSeed);

        Reseed();
        const unsigned ours = nfs::race::WRoadNetwork_ResetBarriers(nullptr);
        KeepOurs();
        Reseed();
        const unsigned theirs = original();
        snprintf(what, sizeof what, "clearbits[%u] ret", c);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "clearbits[%u] mem", c);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x007653b0, "WRoadNetwork_ResetBarriers", ClearBits7653b0Case);

// Два прыжка по одной паре таблиц: слово-код умножается на 32 и складывается
// с 0x009B38BC, знаковое слово на +0x0E этой записи умножается на 64 и
// складывается с 0x009B38B8. Отрицательный слот или НУЛЕВАЯ СУММА первого
// прыжка дают запасную запись 0x009B3830 -- `je` стоит после `add`, то есть
// проверяется сумма, а не база; разбор ловит это, обнулив базу при коде ноль.
//
// У 0x00765450 порядок чтений важен и разбор его гоняет: слово +0x0E ПРАВОЙ
// записи читается дважды -- на знак и, уже ПОСЛЕ записи out[0], на ответ.
// Поэтому среди случаев есть out, который лежит поверх правой записи.
int LookupPair765Case() {
    using LookupFn = void* NFS_STDCALL(const unsigned short*, unsigned);
    using ResolveFn = unsigned char NFS_STDCALL(const void*, void**);
    LookupFn* const lookup = nfs::OriginalAt<LookupFn>(0x00765410);
    ResolveFn* const resolve = nfs::OriginalAt<ResolveFn>(0x00765450);

    Borrowed narrow(0x009b38bc);   // записи по 0x20
    Borrowed wide(0x009b38b8);     // записи по 0x40

    // Слоты: ноль, положительный, максимальный положительный и два
    // отрицательных -- граница у оригинала знаковая, шестнадцатибитная.
    static const short kSlotValues[8] = {0, 1, 7, 0x7fff, -1, -2, 0x100, 0};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned zero = 0; zero < 2u; ++zero) {
        Reseed();
        char* const narrowTable = reinterpret_cast<char*>(gWork + 0x200);
        for (unsigned r = 0; r < 8u; ++r) {
            At<short>(narrowTable + r * 0x20, 0xe) = kSlotValues[r];
        }
        narrow.Set(zero != 0u ? reinterpret_cast<void*>(0)
                              : static_cast<void*>(narrowTable));
        wide.Set(gWork + 0x1800);
        memcpy(gSeed, gWork, sizeof gSeed);

        // ---- 0x00765410 -------------------------------------------------
        // При обнулённой базе код ноль даёт сумму ноль -- ровно ту ветку `je`,
        // ради которой обнуление и сделано. Прочие коды при нулевой базе не
        // берутся: оригинал прочёл бы +0x0E по адресу code*32.
        unsigned short* const codes =
            reinterpret_cast<unsigned short*>(gWork + 0x100);
        for (unsigned i = 0; i < 8u; ++i) {
            codes[i] = static_cast<unsigned short>(i);
        }
        memcpy(gSeed, gWork, sizeof gSeed);
        const unsigned codeCount = (zero != 0u) ? 1u : 8u;
        for (unsigned i = 0; i < codeCount; ++i) {
            void* const ours = nfs::world::WRoadNetwork_GetSegmentProfile(codes, i);
            void* const theirs = lookup(codes, i);
            snprintf(what, sizeof what, "lookup765410[%u,%u]", zero, i);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }

        // ---- 0x00765450 -------------------------------------------------
        // Пары: оба слота годны; левый отрицателен; правый отрицателен; оба.
        // При обнулённой базе -- пары (0,1) и (1,0): нулевым оказывается то
        // левый указатель, то правый, и оба выхода `je` пройдены.
        static const unsigned short kPairs[][2] = {
            {1u, 2u}, {4u, 1u}, {1u, 5u}, {4u, 5u}, {0u, 1u}, {1u, 0u},
            {3u, 3u},   // один и тот же id с обеих сторон
        };
        for (unsigned p = 0; p < sizeof kPairs / sizeof kPairs[0]; ++p) {
            if (zero != 0u && kPairs[p][0] != 0u && kPairs[p][1] != 0u) {
                continue;   // при нулевой базе ненулевой id -- чтение мусора
            }
            for (unsigned place = 0; place < 3u; ++place) {
                Reseed();
                void* const pair = gWork + 0x100;
                At<unsigned short>(pair, 0) = kPairs[p][0];
                At<unsigned short>(pair, 2) = kPairs[p][1];

                void** out = nullptr;
                if (place == 0u) {
                    out = reinterpret_cast<void**>(gWork + 0x140);
                } else if (place == 1u) {
                    out = reinterpret_cast<void**>(pair);    // out поверх пары
                } else {
                    // out поверх ПРАВОЙ записи: out[0] ложится на её +0x0C..
                    // +0x0F и накрывает то самое слово +0x0E.
                    out = reinterpret_cast<void**>(narrowTable +
                                                   kPairs[p][1] * 0x20 + 0xc);
                }
                memcpy(gSeed, gWork, sizeof gSeed);

                Reseed();
                const unsigned char ours =
                    nfs::world::WRoadNetwork_GetSegmentProfiles(nullptr, pair, out);
                KeepOurs();
                Reseed();
                const unsigned char theirs = resolve(pair, out);
                snprintf(what, sizeof what, "resolve[%u,%u,%u] ret", zero, p,
                         place);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "resolve[%u,%u,%u] mem", zero, p,
                         place);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00765410, "WRoadNetwork_GetSegmentProfile и WRoadNetwork_GetSegmentProfiles",
              LookupPair765Case);

// Два счёта в первых двух байтах объекта, оба БЕЗЗНАКОВЫЕ (`movzx`), и флаг
// решает, с какого конца идти:
//   флаг взведён  -- индексы 0 .. (byte0 - byte1 - 1) вперёд;
//   флаг сброшен  -- byte1 штук назад от byte0 - 1.
// Во втором случае индекс уходит в минус, если byte1 больше byte0 -- это
// арифметика оригинала, и разбор её гоняет: объект лежит НЕ в начале арены,
// чтобы отрицательное смещение осталось внутри неё.
int CountOfKind76e890Case() {
    using Fn = int NFS_THISCALL(const void*, unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x0076e890);

    static const unsigned char kPairs[][2] = {
        {0u, 0u},   {1u, 0u},     {0u, 1u},    {5u, 2u},  {2u, 5u},
        {255u, 0u}, {0u, 255u},   {255u, 255u},{10u, 10u},{3u, 3u},
    };
    static const unsigned char kFlags[] = {0u, 1u, 0xffu};

    void* const self = gWork + 0x400;

    int bad = 0;
    char what[64];
    Sprinkle();
    Reseed();
    // Младший полубайт каждого слова -- то, что функция считает. Каждое
    // четвёртое слово даёт единицу, остальные -- нет; 0x11 и 0x21 обязаны
    // считаться, 0x10 и 0x1F -- нет.
    for (unsigned i = 0; i < 512u; ++i) {
        At<unsigned>(gWork, i * 4u) =
            0x30000000u + ((i % 4u == 0u) ? 0x11u : (0x10u + i % 4u));
    }
    memcpy(gSeed, gWork, sizeof gSeed);

    for (unsigned p = 0; p < sizeof kPairs / sizeof kPairs[0]; ++p) {
        for (unsigned f = 0; f < sizeof kFlags / sizeof kFlags[0]; ++f) {
            Reseed();
            At<unsigned char>(self, 0) = kPairs[p][0];
            At<unsigned char>(self, 1) = kPairs[p][1];
            memcpy(gSeed, gWork, sizeof gSeed);
            const int ours =
                nfs::world::WRoadProfile_GetNumTrafficLanes(self, kFlags[f]);
            const int theirs = original(self, kFlags[f]);
            snprintf(what, sizeof what, "countofkind[%u,%u]", p, f);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x0076e890, "WRoadProfile_GetNumTrafficLanes", CountOfKind76e890Case);

// Обход таблицы за +0x08 в поисках слова, равного первому аргументу. Индекс
// записи -- НЕ счётчик цикла: он получается одним из двух ЗНАКОВЫХ делений,
// и какое из них -- решает сравнение table[0] с table[+8]. Слово читается по
// table + 0x4E + 64 * k и маскируется 0x7FFF, поэтому старший бит в таблице
// поставлен нарочно: без маски совпадения не будет.
//
// Нулевой делитель не подставляется: `idiv` на нуле -- #DE у обеих сторон.
// Нулевой счёт берётся только там, где до деления не доходит (i >= table[0]).
int Contains7700b0Case() {
    using Fn = unsigned char NFS_THISCALL(const void*, int, unsigned char);
    Fn* const original = nfs::OriginalAt<Fn>(0x007700b0);

    // first, second, курсор таблицы (+4), стартовый индекс объекта (+4)
    struct Shape { int first; int second; int cursor; int start; };
    static const Shape kShapes[] = {
        {4, 8, 0, 0},      // first < second  -- деление на first
        {4, 8, 3, 2},
        {4, 8, 0, -2},     // отрицательный старт: остаток тоже отрицателен
        {8, 4, 0, 0},      // first >= second -- деление на second
        {8, 4, 5, 3},
        {4, 4, 1, 0},      // равные
        {8, 4, 0, -2},
        {0, 0, 0, 0},      // счёт ноль: выход до деления
        {4, 8, 0, 4},      // старт равен счёту: выход до деления
        {4, 8, 0, 100},
    };
    static const int kWanted[] = {0, 1, 0x0123, 0x7fff, 0x8000, -1,
                                  0x7fffffff};
    static const unsigned char kFlags[] = {0u, 1u};

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned s = 0; s < sizeof kShapes / sizeof kShapes[0]; ++s) {
        for (unsigned nulled = 0; nulled < 2u; ++nulled) {
            Reseed();
            char* const table = reinterpret_cast<char*>(gWork + 0x400);
            At<int>(table, 0) = kShapes[s].first;
            At<int>(table, 4) = kShapes[s].cursor;
            At<int>(table, 8) = kShapes[s].second;
            for (unsigned k = 0; k < 8u; ++k) {
                // Старший бит взведён: маска 0x7FFF обязана его снять.
                At<unsigned short>(table + k * 64, 0x4e) =
                    static_cast<unsigned short>(0x8000u | (0x0120u + k * 3u));
            }
            At<void*>(gWork, 8) = nulled != 0u ? nullptr
                                               : static_cast<void*>(table);
            At<int>(gWork, 4) = kShapes[s].start;
            memcpy(gSeed, gWork, sizeof gSeed);

            for (unsigned w = 0; w < sizeof kWanted / sizeof kWanted[0]; ++w) {
                for (unsigned f = 0; f < sizeof kFlags / sizeof kFlags[0];
                     ++f) {
                    const unsigned char ours = static_cast<unsigned char>(
                        nfs::ai::WRoadNav_IsSegmentInCookieTrail(gWork, kWanted[w],
                                                      kFlags[f]));
                    const unsigned char theirs =
                        original(gWork, kWanted[w], kFlags[f]);
                    snprintf(what, sizeof what, "contains7700b0[%u,%u,%u,%u]",
                             s, nulled, w, f);
                    bad += CompareWords(what, &ours, &theirs, sizeof ours);
                }
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x007700b0, "WRoadNav_IsSegmentInCookieTrail", Contains7700b0Case);

// std::fill_n по записям в десять и двенадцать слов. Две вещи оригинала, и обе
// проверяются: проверка нуля стоит ВНУТРИ цикла, а приёмник двигается независимо
// от того, писал он или нет (поэтому нулевой приёмник со счётом 1 безопасен, а
// со счётом 2 оригинал пишет по адресу 0x28 -- этого разбор не гоняет); и
// пустой счёт отвечает НУЛЁМ, а не тем приёмником, который ему дали.
//
// Наложение приёмника с источником берётся в обе стороны на одно слово:
// `rep movsd` идёт по возрастанию, и наш цикл обязан идти так же.
int Fill772Case() {
    using Fn = void*(void*, unsigned, const void*);
    Fn* const tenWords = nfs::OriginalAt<Fn>(0x00772610);
    Fn* const twelveWords = nfs::OriginalAt<Fn>(0x00772640);

    static const unsigned kCounts[] = {0u, 1u, 2u, 3u};

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned which = 0; which < 2u; ++which) {
        Fn* const original = which == 0u ? tenWords : twelveWords;
        for (unsigned c = 0; c < sizeof kCounts / sizeof kCounts[0]; ++c) {
            for (unsigned place = 0; place < 5u; ++place) {
                if (place == 4u && kCounts[c] > 1u) {
                    continue;   // нулевой приёмник дальше первого витка пишет
                }               // по адресу 0x28 -- повторять нечем
                void* const value = gWork + 0x200;
                void* dest = nullptr;
                switch (place) {
                    case 0: dest = gWork + 0x800; break;   // врозь
                    case 1: dest = value; break;           // ровно поверх
                    case 2: dest = gWork + 0x204; break;   // на слово вперёд
                    case 3: dest = gWork + 0x1fc; break;   // на слово назад
                    default: dest = nullptr; break;
                }

                Reseed();
                void* const ours = which == 0u
                                       ? nfs::stl::FillTenWordRecords(dest,
                                                                kCounts[c],
                                                                value)
                                       : nfs::stl::FillTwelveWordRecords(dest,
                                                                kCounts[c],
                                                                value);
                KeepOurs();
                Reseed();
                void* const theirs = original(dest, kCounts[c], value);
                snprintf(what, sizeof what, "fill[%u,%u,%u] ret", which, c,
                         place);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);
                snprintf(what, sizeof what, "fill[%u,%u,%u] mem", which, c,
                         place);
                bad += CompareArena(what);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00772610, "FillTenWordRecords и FillTwelveWordRecords", Fill772Case);

// Один шаг итератора по списку блоков. Переписано с дизассемблера, а не понято
// целиком, поэтому и разбор гоняет форму, а не смысл: важно, что голова внешнего
// списка достаётся ДВУМЯ загрузками (`mov edx,[ecx+4]`, `mov edx,[edx]`) и
// перечитывается внутри обхода каждый виток, и что исчерпанная ветка кладёт в
// +0xC и +0x10 ноль из `33 c0`, а не что-нибудь другое.
//
// Восемь форм закрывают все четыре `ret`: ранний выход по +0x10; шаг курсора;
// пустой внешний список; выход по часовому сразу; совпадение на первом,
// на третьем узле; проход до часового без совпадения; и путь через +0x11 = 0
// с исчерпанным счётом.
int Advance77a740Case() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0077a740);

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned shape = 0; shape < 9u; ++shape) {
        Reseed();

        void* const marker = reinterpret_cast<void*>(0x0badf00du);
        char* const holder = reinterpret_cast<char*>(gWork + 0x100);
        char* const outer = reinterpret_cast<char*>(gWork + 0x120);
        char* const guard = reinterpret_cast<char*>(gWork + 0x200);
        char* const nodes[3] = {
            reinterpret_cast<char*>(gWork + 0x300),
            reinterpret_cast<char*>(gWork + 0x340),
            reinterpret_cast<char*>(gWork + 0x380),
        };

        At<void*>(gWork, 0) = marker;
        At<char*>(gWork, 4) = holder;
        At<char*>(holder, 0) = (shape == 2u || shape == 3u) ? nullptr : outer;
        At<char*>(outer, 4) = guard;
        At<char*>(gWork, 0xc) = reinterpret_cast<char*>(gWork + 0x700);
        At<int>(gWork, 8) = (shape == 1u) ? 3 : ((shape == 8u) ? -1 : 0);
        At<unsigned char>(gWork, 0x10) =
            (shape == 0u) ? 0u : ((shape == 7u) ? 0xffu : 1u);
        At<unsigned char>(gWork, 0x11) =
            (shape == 1u || shape == 2u || shape == 8u) ? 0u : 1u;

        for (unsigned n = 0; n < 3u; ++n) {
            At<char*>(nodes[n], 0) =
                (n + 1u < 3u) ? nodes[n + 1] : guard;
            At<void*>(nodes[n], 0xc) =
                reinterpret_cast<void*>(0x51510000u + n);
        }
        if (shape == 5u) {
            At<void*>(nodes[0], 0xc) = marker;          // совпало сразу
        } else if (shape == 6u || shape == 7u) {
            At<void*>(nodes[2], 0xc) = marker;          // совпало на третьем
        }
        At<char*>(gWork, 0x14) = (shape == 4u) ? guard : nodes[0];

        memcpy(gSeed, gWork, sizeof gSeed);

        Reseed();
        void* const ours = nfs::world::WGridNode_iterator_GetIndPtr(gWork);
        KeepOurs();
        Reseed();
        void* const theirs = original(gWork);
        // Отдельно от арены: возвращаемое значение здесь и было дефектом --
        // подмена объявлена void, объект она меняла верно, и сравнение одной
        // только памяти проходило. Двенадцать вызывающих читают eax.
        snprintf(what, sizeof what, "advance77a740[%u] ret", shape);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "advance77a740[%u] mem", shape);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x0077a740, "WGridNode_iterator_GetIndPtr", Advance77a740Case);

// Обратный вычитатель для сортировки: два первых аргумента не читаются вовсе,
// а вычитание идёт ЧЕТВЁРТЫЙ минус ТРЕТИЙ, а не наоборот. Пары подобраны так,
// чтобы перепутанный порядок был виден по знаку, и так, чтобы разность
// переполняла int -- у оригинала это просто `sub`.
//
// Вызов на месте (оба указателя на одно слово) обязателен: ответ там ноль
// при любом значении, и лишнее чтение сразу видно.
int Compare78b8b0Case() {
    using Fn = int(void*, void*, const int*, const int*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0078b8b0);

    static const int kValues[] = {0,
                                  1,
                                  -1,
                                  0x7fffffff,
                                  static_cast<int>(0x80000000u),
                                  -2,
                                  0x40000000};

    int* const left = reinterpret_cast<int*>(gWork + 0x100);
    int* const right = reinterpret_cast<int*>(gWork + 0x104);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned a = 0; a < sizeof kValues / sizeof kValues[0]; ++a) {
        for (unsigned b = 0; b < sizeof kValues / sizeof kValues[0]; ++b) {
            Reseed();
            *left = kValues[a];
            *right = kValues[b];
            memcpy(gSeed, gWork, sizeof gSeed);

            int ours = nfs::net::Compare_78b8b0(nullptr, nullptr, left,
                                                    right);
            int theirs = original(nullptr, nullptr, left, right);
            snprintf(what, sizeof what, "cmp78b8b0[%u,%u]", a, b);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);

            // На месте: один и тот же адрес обоими аргументами.
            ours = nfs::net::Compare_78b8b0(nullptr, nullptr, left, left);
            theirs = original(nullptr, nullptr, left, left);
            snprintf(what, sizeof what, "cmp78b8b0self[%u,%u]", a, b);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x0078b8b0, "Compare_78b8b0", Compare78b8b0Case);

// Сумма четырёх int одной группы: группы начинаются с +0x34 и повторяются
// через 48 байт. Аргумент 3 -- не группа, а «все три», и оригинал там ведёт
// две суммы сразу, складывая их в конце; сложение ассоциативно, но проверить
// это дешевле, чем поверить.
//
// Аргумент ничем не ограничен: 4 и больше читают за третьей группой, -1 --
// перед первой. Обе арифметики оригинала гоняются; объект стоит так, чтобы и
// то и другое осталось внутри арены.
int SumGroup791b00Case() {
    using Fn = int NFS_THISCALL(const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00791b00);

    static const int kGroups[] = {-2, -1, 0, 1, 2, 3, 4, 5};

    void* const self = gWork + 0x200;

    int bad = 0;
    char what[64];
    Sprinkle();
    Reseed();
    // Значения на переполнение: сумма группы 2 нарочно уходит за int.
    static const int kFill[] = {0,          1,           -1, 0x7fffffff,
                                static_cast<int>(0x80000000u), 2, -3, 0x40000000};
    for (unsigned i = 0; i < 200u; ++i) {
        At<int>(self, i * 4u) = kFill[i % (sizeof kFill / sizeof kFill[0])];
    }
    memcpy(gSeed, gWork, sizeof gSeed);

    for (unsigned g = 0; g < sizeof kGroups / sizeof kGroups[0]; ++g) {
        const int ours = nfs::net::SumGroup_791b00(self, kGroups[g]);
        const int theirs = original(self, kGroups[g]);
        snprintf(what, sizeof what, "sumgroup[%u]", g);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x00791b00, "SumGroup_791b00", SumGroup791b00Case);

// Копирование полей с +0x0C по +0x28, из которых два -- ОДИНОЧНЫЕ БАЙТЫ
// (+0x1C и +0x28), а +0x04 и +0x08 пропущены нарочно. В первое слово ложится
// константа 0x008B7518.
//
// Оригинал допускает вызов на месте: он пишет [eax] раньше всех чтений, но
// нулевого слова источника не читает. Разбор зовёт и так -- разойдись порядок,
// это было бы видно.
int CopyInto7a9e60Case() {
    using Fn = void* NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007a9e60);

    int bad = 0;
    char what[64];
    Sprinkle();
    for (unsigned place = 0; place < 4u; ++place) {
        void* self = gWork + 0x100;
        void* source = gWork + 0x200;
        if (place == 1u) {
            source = self;                      // на месте
        } else if (place == 2u) {
            source = reinterpret_cast<char*>(self) + 4;   // внахлёст вперёд
        } else if (place == 3u) {
            self = reinterpret_cast<char*>(gWork) + 0x204;
            source = gWork + 0x200;                       // внахлёст назад
        }

        Reseed();
        void* const ours = nfs::frontend::CopyInto_7a9e60(self, source);
        KeepOurs();
        Reseed();
        void* const theirs = original(self, source);
        snprintf(what, sizeof what, "copyinto[%u] ret", place);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
        snprintf(what, sizeof what, "copyinto[%u] mem", place);
        bad += CompareArena(what);
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x007a9e60, "CopyInto_7a9e60", CopyInto7a9e60Case);

// Односвязный список, вшитый в объект на +0x1B4, у которого узел лежит на
// четыре байта РАНЬШЕ своего же слова связи: часовой -- self+0x1B0, а его
// слово связи -- self+0x1B4, поэтому пустой список задаётся не нулём, а
// ссылкой на self+0x1B4.
//
// Нулевая связь разбором не гоняется: оригинал делает `xor eax,eax` и тут же
// безусловно `mov ecx,[eax+0xc]` -- падают обе стороны одинаково.
//
// Ключ -- одно поле объекта на +0xC узла, и какое (+0x18 или +0x10), решает
// байт +0x1C аргумента; выбор делается на обеих сторонах сравнения, поэтому в
// данных +0x10 и +0x18 расходятся.
int FindByKey7aeb90Case() {
    using Fn = void* NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007aeb90);

    int bad = 0;
    char what[64];
    Sprinkle();

    for (unsigned shape = 0; shape < 4u; ++shape) {   // 0 -- список пуст
        for (unsigned wide = 0; wide < 2u; ++wide) {
            for (unsigned wanted = 0; wanted < 4u; ++wanted) {
                Reseed();
                char* const sentinel = reinterpret_cast<char*>(gWork) + 0x1b0;
                char* const nodes[3] = {
                    reinterpret_cast<char*>(gWork + 0x400),
                    reinterpret_cast<char*>(gWork + 0x440),
                    reinterpret_cast<char*>(gWork + 0x480),
                };
                char* const held[3] = {
                    reinterpret_cast<char*>(gWork + 0x800),
                    reinterpret_cast<char*>(gWork + 0x840),
                    reinterpret_cast<char*>(gWork + 0x880),
                };
                const unsigned length = shape;   // 0..3 узлов

                for (unsigned n = 0; n < 3u; ++n) {
                    At<char*>(nodes[n], 4) =
                        (n + 1u < length) ? nodes[n + 1] + 4 : sentinel + 4;
                    At<char*>(nodes[n], 0xc) = held[n];
                    At<int>(held[n], 0x10) = 0x100 + static_cast<int>(n);
                    At<int>(held[n], 0x18) = 0x200 + static_cast<int>(n);
                }
                At<char*>(gWork, 0x1b4) =
                    (length == 0u) ? sentinel + 4 : nodes[0] + 4;

                char* const key = reinterpret_cast<char*>(gWork + 0xc00);
                At<unsigned char>(key, 0x1c) =
                    static_cast<unsigned char>(wide != 0u ? 1u : 0u);
                // wanted 0..2 -- ключ n-го узла, 3 -- которого нет ни у кого.
                At<int>(key, 0x10) =
                    (wanted < 3u) ? 0x100 + static_cast<int>(wanted) : 0x999;
                At<int>(key, 0x18) =
                    (wanted < 3u) ? 0x200 + static_cast<int>(wanted) : 0x999;
                memcpy(gSeed, gWork, sizeof gSeed);

                void* const ours = nfs::frontend::FindByKey_7aeb90(gWork, key);
                void* const theirs = original(gWork, key);
                snprintf(what, sizeof what, "findbykey[%u,%u,%u]", shape, wide,
                         wanted);
                bad += CompareWords(what, &ours, &theirs, sizeof ours);

                // Нулевой ключ -- отдельный выход, ещё до чтения списка.
                void* const oursNull =
                    nfs::frontend::FindByKey_7aeb90(gWork, nullptr);
                void* const theirsNull = original(gWork, nullptr);
                snprintf(what, sizeof what, "findbykeynull[%u,%u,%u]", shape,
                         wide, wanted);
                bad += CompareWords(what, &oursNull, &theirsNull,
                                    sizeof oursNull);
            }
        }
    }
    Sprinkle();
    return bad;
}

NFS_DIFF_CASE(0x007aeb90, "FindByKey_7aeb90", FindByKey7aeb90Case);

// Обе разбирают double по битам и через x87 не ходят ни одной инструкцией.
// Поэтому и разбор не ходит: аргумент подаётся ДВУМЯ СЛОВАМИ. У 0x007D9DF0
// наша подмена так и объявлена, а у 0x007CA1B0 она берёт double -- её адрес
// приводится к паре слов. Соглашение то же (cdecl, восемь байт на стеке), а
// биты доходят как есть: пропусти мы их через `double`-аргумент, компилятор
// был бы вправе протащить их через `fld`, и сигнальный NaN погас бы ещё до
// вызова -- сравнение перестало бы говорить о функции.
//
// Набор закрывает обе: ноль и минус ноль, денормаль, единица, наибольшее
// конечное, обе бесконечности, тихий NaN с обоими знаками, сигнальный NaN с
// мантиссой в старшем и в младшем слове (у оригинала это `shl edx,0xd` и
// отдельная проверка младшего слова -- два разных пути к четвёрке), и число с
// показателем 0x7FE, которое NaN'ом не является.
const unsigned kDoubleBits[][2] = {
    {0x00000000u, 0x00000000u},   // +0
    {0x00000000u, 0x80000000u},   // -0
    {0x00000001u, 0x00000000u},   // денормаль
    {0x00000000u, 0x3ff00000u},   // 1.0
    {0xffffffffu, 0x7fefffffu},   // DBL_MAX
    {0x00000000u, 0x7ff00000u},   // +INF
    {0x00000000u, 0xfff00000u},   // -INF
    {0x00000000u, 0x7ff80000u},   // тихий NaN
    {0x00000000u, 0xfff80000u},   // тихий NaN со знаком
    {0x00000001u, 0x7ff00000u},   // сигнальный: мантисса в младшем слове
    {0x00000000u, 0x7ff40000u},   // сигнальный: мантисса в старшем
    {0x00000000u, 0xfff40000u},   // он же со знаком -- маска 0x7FF8 снимает знак
    {0x00000000u, 0x7fe00000u},   // не NaN: показатель на единицу меньше
    {0xffffffffu, 0x7ff7ffffu},   // сигнальный, мантисса везде
};
const unsigned kDoubleCount = sizeof kDoubleBits / sizeof kDoubleBits[0];

int DoubleBitsCase() {
    using RawFn = int(unsigned, unsigned);
    RawFn* const isnan = nfs::OriginalAt<RawFn>(0x007ca1b0);
    RawFn* const classify = nfs::OriginalAt<RawFn>(0x007d9df0);
    RawFn* const oursIsnan = reinterpret_cast<RawFn*>(&nfs::runtime::DoubleClassification::IsNaN);

    int bad = 0;
    char what[64];
    for (unsigned i = 0; i < kDoubleCount; ++i) {
        const unsigned low = kDoubleBits[i][0];
        const unsigned high = kDoubleBits[i][1];

        int ours = oursIsnan(low, high);
        int theirs = isnan(low, high);
        snprintf(what, sizeof what, "isnan7ca1b0[%u]", i);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);

        ours = nfs::runtime::DoubleExponent::ClassifyBits(low, high);
        theirs = classify(low, high);
        snprintf(what, sizeof what, "classify7d9df0[%u]", i);
        bad += CompareWords(what, &ours, &theirs, sizeof ours);
    }
    return bad;
}

NFS_DIFF_CASE(0x007ca1b0, "DoubleClassification::IsNaN и ClassifyDouble_7d9df0",
              DoubleBitsCase);

// Пересборка double с заданным показателем: знак и четыре старших бита
// мантиссы остаются, одиннадцать бит показателя становятся power + 0x3FE.
// Запись -- ОДНО шестнадцатибитное слово, и сдвинутое значение НЕ обрезается
// до одиннадцати бит: показатель, у которого смещённая форма доросла до 0x800,
// кладёт свой старший бит на знак. Отсюда и степени вроде 0x401 и 0x402 в
// наборе, и 0x7FFFFFFF, где переполняет само сложение.
//
// Сигнальных NaN в наборе нет намеренно. Оригинал начинается с
// `fld QWORD [ebp+8]` / `fstp QWORD [ebp-0x10]`, а `fld` сигнальный NaN ГАСИТ;
// наше тело копирует биты через union. Сойдутся они или нет, зависит ещё и от
// того, чем компилятор материализует аргумент `double` у вызывающего, --
// сравнение сказало бы не о функции. Это известная дыра разбора, а не
// проверенное равенство.
int SetExponent7d9d20Case() {
    using Fn = double(double, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x007d9d20);

    static const unsigned kSafeBits[][2] = {
        {0x00000000u, 0x00000000u},   // +0
        {0x00000000u, 0x80000000u},   // -0
        {0x00000001u, 0x00000000u},   // денормаль
        {0x00000000u, 0x3ff00000u},   // 1.0
        {0x00000000u, 0xbff00000u},   // -1.0
        {0xffffffffu, 0x7fefffffu},   // DBL_MAX
        {0x00000000u, 0x7ff00000u},   // +INF
        {0x00000000u, 0xfff00000u},   // -INF
        {0x00000000u, 0x7ff80000u},   // тихий NaN
        {0x0000000fu, 0x400f0000u},   // все четыре сохраняемых бита мантиссы
    };
    static const int kPowers[] = {0,
                                  1,
                                  -1,
                                  2,
                                  -0x3fe,
                                  0x3ff,
                                  0x401,
                                  0x402,
                                  100,
                                  0x7fffffff,
                                  static_cast<int>(0x80000000u)};

    int bad = 0;
    char what[64];
    for (unsigned v = 0; v < sizeof kSafeBits / sizeof kSafeBits[0]; ++v) {
        double value;
        memcpy(&value, kSafeBits[v], sizeof value);
        for (unsigned p = 0; p < sizeof kPowers / sizeof kPowers[0]; ++p) {
            const double ours =
                nfs::runtime::DoubleExponent::Replace(value, kPowers[p]);
            const double theirs = original(value, kPowers[p]);
            unsigned char ob[8], tb[8];
            memcpy(ob, &ours, sizeof ob);
            memcpy(tb, &theirs, sizeof tb);
            snprintf(what, sizeof what, "setexp[%u,%u]", v, p);
            bad += CompareWords(what, ob, tb, sizeof ob);
        }
    }
    return bad;
}

NFS_DIFF_CASE(0x007d9d20, "SetExponent_7d9d20", SetExponent7d9d20Case);

// Единственная подмена блока, которая трогает не память, а машину: она читает
// слово управления x87, подменяет выбранные маской биты и кладёт обратно.
// Поэтому разбор сам выставляет слово в одно и то же известное значение ПЕРЕД
// каждой из сторон, сам считывает, что каждая оставила, и возвращает исходное
// слово на выходе -- иначе следующий разбор считал бы с другой точностью
// округления, а вторая половина пары -- не с той, что первая.
//
// Все подставляемые слова оставляют биты 0..5 взведёнными: снятая маска
// исключений сорвала бы первую же операцию с плавающей точкой -- и не здесь, а
// в чужом разборе, много позже.
//
// Оригинал расширяет старое слово ЗНАКОМ и когда подмешивает его, и когда
// отвечает (`movsx`), поэтому среди стартовых слов есть одно со взведённым
// старшим битом.
int ControlFpu7dac10Case() {
    using Fn = int(int, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x007dac10);

    unsigned short saved = 0;
    __asm__ __volatile__("fnstcw %0" : "=m"(saved));

    static const unsigned short kStarts[] = {0x037fu, 0x027fu, 0x0f7fu,
                                             0xff3fu};
    struct Pair { int value; int mask; };
    static const Pair kPairs[] = {
        {0x00000000, 0x00000000},            // маска пуста: чистый опрос
        {static_cast<int>(0xffffffffu), 0x00000000},
        {0x00000000, 0x00000300},            // точность: одинарная
        {0x00000200, 0x00000300},            // двойная
        {0x00000300, 0x00000300},
        {0x00000400, 0x00000c00},            // округление вниз
        {0x00000800, 0x00000c00},            // вверх
        {0x00000c00, 0x00000c00},            // усечением
        {0x00000000, 0x00000f00},
        {0x0000037f, 0x0000ffff},
        {static_cast<int>(0x0000ffffu), 0x0000ffff},
        {0x0000027f, static_cast<int>(0xffffffffu)},
        {static_cast<int>(0xffffffffu), static_cast<int>(0xffff0000u)},
        {static_cast<int>(0x80000000u), static_cast<int>(0x80000000u)},
    };

    int bad = 0;
    char what[64];
    for (unsigned s = 0; s < sizeof kStarts / sizeof kStarts[0]; ++s) {
        for (unsigned p = 0; p < sizeof kPairs / sizeof kPairs[0]; ++p) {
            const unsigned short start = kStarts[s];
            unsigned short ourWord = 0;
            unsigned short theirWord = 0;

            __asm__ __volatile__("fldcw %0" : : "m"(start) : "memory");
            const int ours =
                nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(
                    kPairs[p].value, kPairs[p].mask);
            __asm__ __volatile__("fnstcw %0" : "=m"(ourWord));

            __asm__ __volatile__("fldcw %0" : : "m"(start) : "memory");
            const int theirs = original(kPairs[p].value, kPairs[p].mask);
            __asm__ __volatile__("fnstcw %0" : "=m"(theirWord));

            snprintf(what, sizeof what, "controlfpu[%u,%u] ret", s, p);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
            snprintf(what, sizeof what, "controlfpu[%u,%u] cw", s, p);
            bad += CompareWords(what, &ourWord, &theirWord, sizeof ourWord);
        }
    }

    __asm__ __volatile__("fldcw %0" : : "m"(saved) : "memory");
    return bad;
}

NFS_DIFF_CASE(0x007dac10, "ControlFpu_7dac10", ControlFpu7dac10Case);

// __aulldiv: беззнаковое деление 64 на 64, stdcall, `ret 0x10`, ответ в edx:eax.
//
// Две ветки. Короткая -- делитель влезает в 32 бита: два `div` подряд.
// Длинная -- обе величины сдвигаются вправо, пока делитель не влезет, потом
// одно деление, умножение назад и шаг вниз на единицу, если перебрало (`dec
// esi`). Разбор гоняет обе, и особо -- случаи, где поправка на единицу
// срабатывает: делитель чуть больше половины делимого, делимое с единицами в
// младших разрядах.
//
// Нулевого делителя в наборе нет: `div` на нуле -- #DE у обеих сторон.
int Divide64Case() {
    using Fn = unsigned long long NFS_STDCALL(unsigned long long,
                                              unsigned long long);
    Fn* const original = nfs::OriginalAt<Fn>(0x007dcb40);

    static const unsigned long long kValues[] = {
        0ull,
        1ull,
        2ull,
        0x7fffffffull,
        0x80000000ull,
        0xffffffffull,
        0x100000000ull,
        0x100000001ull,
        0x123456789abcdef0ull,
        0x7fffffffffffffffull,
        0x8000000000000000ull,
        0xffffffff00000000ull,
        0xfffffffffffffffeull,
        0xffffffffffffffffull,
    };
    const unsigned count = sizeof kValues / sizeof kValues[0];

    int bad = 0;
    char what[64];
    for (unsigned a = 0; a < count; ++a) {
        for (unsigned b = 0; b < count; ++b) {
            if (kValues[b] == 0ull) {
                continue;   // #DE у обеих сторон, сравнивать нечем
            }
            const unsigned long long ours =
                nfs::runtime::UnsignedDivision::Quotient(kValues[a], kValues[b]);
            const unsigned long long theirs = original(kValues[a], kValues[b]);
            snprintf(what, sizeof what, "aulldiv[%u,%u]", a, b);
            bad += CompareWords(what, &ours, &theirs, sizeof ours);
        }
    }
    return bad;
}

NFS_DIFF_CASE(0x007dcb40, "UnsignedDivide64_7dcb40", Divide64Case);

// Регистрации стоят рядом со своими телами выше. Повторный сводный
// список, который здесь стоял, заводил каждый из двадцати двух разборов
// по второму разу: стенд считал 320 разборов вместо 298 и гонял половину
// файла дважды.


}  // namespace
