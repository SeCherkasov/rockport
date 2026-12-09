#include "game/world/legacy/wworldpos.h"
#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/audio/formats/packed_integer.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/sim/registered_interface.h"

// Разборы пятнадцатой партии. Сорок семь реализаций партии считают, копируют
// поля или переставляют указатели; из них здесь сорок пять -- всё, кроме двух
// подмен, которые без игровой памяти нечем накормить осмысленно.
//
// Чего здесь нет и почему:
//   0x00401870 и 0x004011C0 стоят с проверкой вызова НА МЕСТЕ: оригинал такое
//     допускает, и это ровно та ошибка, что стоила чёрного мира;
//   0x00852FD0 не зовётся с ключом INT_MIN -- у оригинала на нём idiv падает
//     так же, как у нас, и падение стенда ничего не проверяет;
//   0x00588D60 не зовётся со списком, который кончается нулём: оригинал в этом
//     месте читает [0+4] и падает, и повторять падение нечем.
//
// Глобальные слова образа, которые подмены пишут (0x00988EB8, 0x008F56C4) или
// читают (0x0090D8E4, 0x00992230, 0x009B09BC, 0x00987F6C), разбор
// выставляет сам и возвращает как было: иначе вторая половина пары считала бы
// не то, что первая.

namespace nfs::math {
void UMath_Cross(const float* a, const float* b, float* out);
void* MakePoint_4011c0(void* out, const void* v, unsigned w);
}  // namespace nfs::math

namespace nfs::memory {
int AllBytesEqualEntry(const void* data, int value, unsigned count);
}  // namespace nfs::memory

namespace nfs::math {
unsigned RandomBelow_45d9a0(unsigned bound, unsigned* state);
void* NFS_THISCALL PairOut_6515d0(void* self, void* out);
}  // namespace nfs::math

namespace nfs::frontend {
float* CounterAsFloat_515990(float* out);
unsigned NFS_THISCALL PackClamped_5b2d80(const void* self);
unsigned NFS_THISCALL PositionOf_588d60(void* self, const void* wanted);
void* NFS_THISCALL FirstPayload_586d90(void* self);
void* NFS_THISCALL RowAt_739850(void* self);
void* NFS_THISCALL Push18_516e30(void* self, void* value);
void* NFS_THISCALL SlotAt12_56d720(void* self, unsigned index);
unsigned NFS_THISCALL BothHalves_56f180(void* self, unsigned mask);
void* NFS_THISCALL Construct_56c9f0(void* self);
void* NFS_THISCALL Construct_5bc050(void* self);
void NFS_THISCALL Reset_642d70(void* self);
}  // namespace nfs::frontend

namespace nfs::egami {
void NFS_THISCALL ApplyFlags_7e9ef0(void* self, const void* source);
}  // namespace nfs::egami

namespace nfs::net {
void* Md5Reset_856d90(void* context);
void* FindByKey_852fd0(const void* map, int key);
unsigned Bit9_8371a0(const void* holder);
unsigned Retain_83e460(void* self, int raise);
}  // namespace nfs::net

namespace nfs::race {
unsigned NFS_THISCALL FindShifted_5dd930(void* self, unsigned raw);
void* NFS_THISCALL FindOrTake_5dca40(void* self, void* value);
}  // namespace nfs::race

namespace nfs::lua {
void* FindEntry_607d40(const void* table, const void* key);
void* Reserve_605a60(void* self, int count);
void* PushFlag_605ef0(void* self, const void* value);
}  // namespace nfs::lua

namespace nfs::audio {
void Insert_824500(void** head, void* node);
unsigned char Speech_Manager_IsCopSpeechPlaying(unsigned value);
void* NFS_THISCALL Construct_6253d0(void* self, void* payload, unsigned flag);
void* NFS_THISCALL cStichWrapper_cStichWrapper(void* self, void* owner);
}  // namespace nfs::audio

namespace nfs::render {
float LookupPair_6cb190(unsigned first, unsigned second);
void* NFS_THISCALL Reset_6c0a30(void* self);
void NFS_THISCALL EmitterGroup_SetInheritVelocity(void* self, const float* value);
}  // namespace nfs::render

namespace nfs::memory {
int bCountFreeSlots(const void* self);
unsigned bGetMallocSize(const void* block);
}  // namespace nfs::memory

namespace nfs::ai {
void* ClearField74_41ace0();
void NFS_THISCALL Construct_409e60(void* self);
}  // namespace nfs::ai

namespace nfs::init {
unsigned NFS_THISCALL SlotTaken_6ca110(void* self, unsigned index);
}  // namespace nfs::init

namespace nfs::world {
unsigned NFS_THISCALL Reset14_627860(void* self, void* source);
}  // namespace nfs::world

namespace nfs::sim {
void* NFS_THISCALL Construct_6eeb40(void* self, const void* source);
}  // namespace nfs::sim

namespace nfs::message {
void* NFS_THISCALL Construct_623a90(void* self, void* payload, unsigned second,
                                    unsigned third);
}  // namespace nfs::message

namespace nfs::message {
unsigned char NFS_THISCALL Flag280_626d70(const void* self);
}  // namespace nfs::message

namespace {

// Слово образа по абсолютному адресу: разбор ставит его перед парой вызовов и
// возвращает как было после.
unsigned& Word(unsigned address) {
    return *reinterpret_cast<unsigned*>(address);
}

// Ответ-указатель сравнивается не как адрес, а как смещение от базы: сами
// адреса у двух прогонов разные по построению, а смещение обязано совпасть.
unsigned Offset(const void* base, const void* pointer) {
    if (pointer == nullptr) { return 0xffffffffu; }
    return static_cast<unsigned>(static_cast<const char*>(pointer) -
                                 static_cast<const char*>(base));
}

// Заполнитель: неисписанное поле обязано остаться заполнителем у обеих сторон.
void Poison(void* block, unsigned bytes) {
    memset(block, 0xcd, bytes);
}

// ------------------------------------------------------------ математика

int CrossProductCase() {
    using Fn = void(const float*, const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401870);

    static const float kVectors[][4] = {
        {1.0f, 0.0f, 0.0f, 7.0f},
        {0.0f, 1.0f, 0.0f, -1.5f},
        {3.0f, -4.0f, 5.0f, 0.0f},
        {1e-20f, 1e20f, -1e-20f, 2.0f},
        {0.0f, 0.0f, 0.0f, 9.0f},
        {-0.0f, 1.0f, -0.0f, 0.5f},
    };
    const unsigned n = sizeof(kVectors) / sizeof(kVectors[0]);

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned j = 0; j < n; ++j) {
            float ours[4] = {0.25f, 0.5f, 0.75f, 1.25f};
            float theirs[4] = {0.25f, 0.5f, 0.75f, 1.25f};
            nfs::math::UMath_Cross(kVectors[i], kVectors[j], ours);
            original(kVectors[i], kVectors[j], theirs);
            char what[64];
            snprintf(what, sizeof(what), "cross401870[%u,%u]", i, j);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
        }
    }

    // Вызов на месте. Оригинал открывает восемь байт на стеке и вычитывает
    // туда обе перемножаемые пары до первой записи -- ровно то место, где в
    // ChangeBasis исчез мир.
    for (unsigned i = 0; i < n; ++i) {
        float ours[4], theirs[4];
        char what[64];

        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::UMath_Cross(ours, kVectors[(i + 1) % n], ours);
        original(theirs, kVectors[(i + 1) % n], theirs);
        snprintf(what, sizeof(what), "cross401870 alias a[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);

        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::UMath_Cross(kVectors[(i + 1) % n], ours, ours);
        original(kVectors[(i + 1) % n], theirs, theirs);
        snprintf(what, sizeof(what), "cross401870 alias b[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);

        memcpy(ours, kVectors[i], sizeof(ours));
        memcpy(theirs, kVectors[i], sizeof(theirs));
        nfs::math::UMath_Cross(ours, ours, ours);
        original(theirs, theirs, theirs);
        snprintf(what, sizeof(what), "cross401870 alias all[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int MakePointCase() {
    using Fn = void*(void*, const void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x004011c0);

    static const unsigned kSources[][4] = {
        {0x00000000u, 0x3f800000u, 0xbf800000u, 0x11111111u},
        {0x7f800000u, 0xff800000u, 0x7fc00001u, 0x22222222u},  // inf, snan
        {0x80000000u, 0x00000001u, 0xffffffffu, 0x33333333u},
    };
    static const unsigned kFourth[] = {0u, 0x3f800000u, 0x7fc00001u,
                                       0xdeadbeefu};

    int bad = 0;
    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            unsigned ours[4], theirs[4];
            Poison(ours, sizeof(ours));
            Poison(theirs, sizeof(theirs));
            void* const ourRet =
                nfs::math::MakePoint_4011c0(ours, kSources[i], kFourth[j]);
            void* const theirRet = original(theirs, kSources[i], kFourth[j]);
            char what[64];
            snprintf(what, sizeof(what), "makepoint[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
            // Оригинал возвращает назначение; сравнение одной только памяти
            // этого не видит — так и прошёл мимо дефект 0x0077A740.
            //
            // Сравнивается СМЕЩЕНИЕ от своего назначения, а не сам указатель:
            // две стороны работают по разным буферам, и сырые адреса разойдутся
            // всегда.
            const long ourStep = static_cast<char*>(ourRet) -
                                 reinterpret_cast<char*>(ours);
            const long theirStep = static_cast<char*>(theirRet) -
                                   reinterpret_cast<char*>(theirs);
            snprintf(what, sizeof(what), "makepoint[%u,%u] ret", i, j);
            bad += nfs::diff::CompareWords(what, &ourStep, &theirStep,
                                           sizeof(ourStep));

            // На месте: назначение совпадает с источником.
            unsigned a[4], b[4];
            memcpy(a, kSources[i], sizeof(a));
            memcpy(b, kSources[i], sizeof(b));
            void* const aliasOurs = nfs::math::MakePoint_4011c0(a, a, kFourth[j]);
            void* const aliasTheirs = original(b, b, kFourth[j]);
            snprintf(what, sizeof(what), "makepoint alias[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, a, b, sizeof(a));
            const long aliasOurStep = static_cast<char*>(aliasOurs) -
                                      reinterpret_cast<char*>(a);
            const long aliasTheirStep = static_cast<char*>(aliasTheirs) -
                                        reinterpret_cast<char*>(b);
            snprintf(what, sizeof(what), "makepoint alias[%u,%u] ret", i, j);
            bad += nfs::diff::CompareWords(what, &aliasOurStep,
                                           &aliasTheirStep,
                                           sizeof(aliasOurStep));
        }
    }
    return bad;
}

// ----------------------------------------------------------------- msvc

int MultiplyCase() {
    using Fn = long long NFS_STDCALL(long long, long long);
    Fn* const original = nfs::OriginalAt<Fn>(0x007c5f30);

    static const long long kValues[] = {
        0, 1, -1, 2, 0x7fffffffLL, 0x80000000LL, 0xffffffffLL,
        0x100000000LL, 0x123456789abcdefLL, -0x123456789abcdefLL,
        0x7fffffffffffffffLL, static_cast<long long>(0x8000000000000000ULL),
    };
    const unsigned n = sizeof(kValues) / sizeof(kValues[0]);

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned j = 0; j < n; ++j) {
            const auto ours = static_cast<unsigned long long>(kValues[i]) *
                              static_cast<unsigned long long>(kValues[j]);
            const long long theirs = original(kValues[i], kValues[j]);
            char what[64];
            snprintf(what, sizeof(what), "allmul[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

int AllBytesEqualCase() {
    using Fn = int(const void*, int, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x007c79c0);

    unsigned char data[16];
    int bad = 0;
    for (unsigned pattern = 0; pattern < 4; ++pattern) {
        memset(data, 0x5a, sizeof(data));
        if (pattern == 1) { data[0] = 0x5b; }
        if (pattern == 2) { data[7] = 0x00; }
        if (pattern == 3) { data[15] = 0xff; }
        static const int kValues[] = {0x5a, 0x15a, -0xa6, 0x00, 0xff};
        for (unsigned v = 0; v < sizeof(kValues) / sizeof(kValues[0]); ++v) {
            for (unsigned count = 0; count <= 16; ++count) {
                const int ours =
                    nfs::memory::AllBytesEqualEntry(data, kValues[v], count);
                const int theirs = original(data, kValues[v], count);
                char what[80];
                snprintf(what, sizeof(what), "allequal[p%u,v%u,n%u]", pattern,
                         v, count);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof(ours));
            }
        }
    }
    return bad;
}

int ReadBigEndianCase() {
    using Fn = int(const unsigned char*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x008244ac);

    static const unsigned char kBytes[][4] = {
        {0x00, 0x00, 0x00, 0x00}, {0x7f, 0xff, 0xff, 0xff},
        {0x80, 0x00, 0x00, 0x00}, {0xff, 0xff, 0xff, 0xff},
        {0x12, 0x34, 0x56, 0x78}, {0x00, 0x80, 0x00, 0x01},
    };
    int bad = 0;
    for (unsigned i = 0; i < sizeof(kBytes) / sizeof(kBytes[0]); ++i) {
        for (unsigned width = 0; width <= 4; ++width) {
            const int ours = nfs::audio::ReadSignedBigEndian(kBytes[i], width);
            const int theirs = original(kBytes[i], width);
            char what[64];
            snprintf(what, sizeof(what), "bigendian[%u,w%u]", i, width);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

int CompareClassedCase() {
    using Fn = int(const char*, const char*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0084c110);

    // Таблица классов лежит в образе по 0x008C6F30; символ выше 0x7F читает
    // её ста двадцатью восемью байтами НИЖЕ -- это адресация оригинала, и она
    // тут тоже проверяется.
    static const char* const kWords[] = {
        "", "a", "A", "ab", "abc", "abd", "b", "\x01", "a\x01" "b", "ab\x01",
        "\xff", "\x80z", "z\xff",
    };
    const unsigned n = sizeof(kWords) / sizeof(kWords[0]);

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        for (unsigned j = 0; j < n; ++j) {
            const int ours = nfs::net::ProtocolAscii::CompareNameClasses(kWords[i],
                                                              kWords[j]);
            const int theirs = original(kWords[i], kWords[j]);
            char what[80];
            snprintf(what, sizeof(what), "classed[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

// ---------------------------------------------------------- вычисления

int SameField4Case() {
    using Fn = unsigned(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00401f50);

    unsigned a[4] = {0, 7, 0, 0};
    unsigned b[4] = {1, 7, 2, 3};
    unsigned c[4] = {0, 8, 0, 0};

    const void* const kSides[] = {nullptr, a, b, c};
    int bad = 0;
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            const unsigned ours =
                nfs::sim::RegisteredInterface::SharesRegistry(kSides[i], kSides[j]);
            const unsigned theirs = original(kSides[i], kSides[j]);
            char what[64];
            snprintf(what, sizeof(what), "samefield[%u,%u]", i, j);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

int RandomBelowCase() {
    using Fn = unsigned(unsigned, unsigned*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045d9a0);

    static const unsigned kBounds[] = {0u, 1u, 2u, 7u, 1000u, 0x80000000u,
                                       0xffffffffu};
    static const unsigned kSeeds[] = {0u, 1u, 0x12345678u, 0x80000000u,
                                      0xffffffffu, 0x1d872b41u};
    int bad = 0;
    for (unsigned s = 0; s < sizeof(kSeeds) / sizeof(kSeeds[0]); ++s) {
        for (unsigned b = 0; b < sizeof(kBounds) / sizeof(kBounds[0]); ++b) {
            unsigned ourState = kSeeds[s];
            unsigned theirState = kSeeds[s];
            unsigned ours[2], theirs[2];
            ours[0] = nfs::math::RandomBelow_45d9a0(kBounds[b], &ourState);
            theirs[0] = original(kBounds[b], &theirState);
            ours[1] = ourState;
            theirs[1] = theirState;
            char what[64];
            snprintf(what, sizeof(what), "random[s%u,b%u]", s, b);
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        }
    }
    // Десять шагов подряд: расхождение в перемешивании видно только так.
    unsigned ourState = 0xdeadbeefu;
    unsigned theirState = 0xdeadbeefu;
    for (unsigned step = 0; step < 10; ++step) {
        const unsigned ours = nfs::math::RandomBelow_45d9a0(97u, &ourState);
        const unsigned theirs = original(97u, &theirState);
        char what[64];
        snprintf(what, sizeof(what), "random chain[%u]", step);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        bad += nfs::diff::CompareWords(what, &ourState, &theirState,
                                       sizeof(ourState));
    }
    return bad;
}

int CounterAsFloatCase() {
    using Fn = float*(float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00515990);

    static const unsigned kCounters[] = {0u, 1u, 0x7fffffffu, 0x80000000u,
                                         0xffffffffu, 0x01000001u};
    const unsigned saved = Word(0x00987f6cu);
    int bad = 0;
    for (unsigned i = 0; i < sizeof(kCounters) / sizeof(kCounters[0]); ++i) {
        Word(0x00987f6cu) = kCounters[i];
        float ours = 0.0f;
        float theirs = 0.0f;
        float* const ra = nfs::frontend::CounterAsFloat_515990(&ours);
        float* const rb = original(&theirs);
        char what[64];
        snprintf(what, sizeof(what), "counterfloat[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
        const unsigned oa = Offset(&ours, ra);
        const unsigned ob = Offset(&theirs, rb);
        bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
    }
    Word(0x00987f6cu) = saved;
    return bad;
}

int PackClampedCase() {
    using Fn = unsigned NFS_THISCALL(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b2d80);

    static const int kFields[][4] = {
        {0, 0, 0, 0},
        {255, 255, 255, 255},
        {-1, 256, 128, 0},
        {0x7fffffff, static_cast<int>(0x80000000u), 1, 254},
        {12, 34, 56, 78},
        {-1000, 1000, -1, 255},
    };
    int bad = 0;
    for (unsigned i = 0; i < sizeof(kFields) / sizeof(kFields[0]); ++i) {
        const unsigned ours = nfs::frontend::PackClamped_5b2d80(kFields[i]);
        const unsigned theirs = original(kFields[i]);
        char what[64];
        snprintf(what, sizeof(what), "packclamped[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }
    return bad;
}

int ApplyFlagsCase() {
    using Fn = void NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x007e9ef0);

    int bad = 0;
    for (unsigned mask = 0; mask < 8; ++mask) {
        for (unsigned seed = 0; seed < 3; ++seed) {
            static const unsigned kSeeds[] = {0u, 0xffffffffu, 0x0000f0f0u};
            unsigned source[8] = {0, 0, (mask & 1u) ? 1u : 5u,
                                  (mask & 2u) ? 1u : 0u,
                                  (mask & 4u) ? 1u : 2u, 0, 0, 0};
            unsigned ours[8], theirs[8];
            Poison(ours, sizeof(ours));
            Poison(theirs, sizeof(theirs));
            ours[0] = theirs[0] = kSeeds[seed];
            nfs::egami::ApplyFlags_7e9ef0(ours, source);
            original(theirs, source);
            char what[64];
            snprintf(what, sizeof(what), "applyflags[m%u,s%u]", mask, seed);
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof(ours));
        }
    }
    return bad;
}

int Md5ResetCase() {
    using Fn = void*(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00856d90);

    unsigned ours[24], theirs[24];
    Poison(ours, sizeof(ours));
    Poison(theirs, sizeof(theirs));
    void* const ra = nfs::net::Md5Reset_856d90(ours);
    void* const rb = original(theirs);
    int bad = nfs::diff::CompareWords("md5reset", ours, theirs, sizeof(ours));
    const unsigned oa = Offset(ours, ra);
    const unsigned ob = Offset(theirs, rb);
    bad += nfs::diff::CompareWords("md5reset ret", &oa, &ob, sizeof(oa));
    return bad;
}

// ------------------------------------------------------------- поиск

int FindByKeyCase() {
    using Fn = void*(const void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00852fd0);

    // Узел: +0 следующий, +4 ответ, +8 ключ.
    static unsigned nodes[6][4];
    static void* buckets[4];
    static const int kKeys[] = {0, 1, -1, 3, 7, -7, 11, 4, 100, -100};

    memset(nodes, 0, sizeof(nodes));
    memset(buckets, 0, sizeof(buckets));
    const int kBuckets = 4;
    static const int kStored[6] = {0, 1, -1, 7, -7, 11};
    for (unsigned i = 0; i < 6; ++i) {
        const int magnitude = kStored[i] < 0 ? -kStored[i] : kStored[i];
        const int slot = magnitude % kBuckets;
        nodes[i][0] = reinterpret_cast<unsigned>(buckets[slot]);
        nodes[i][1] = 0xa0000000u + i;
        nodes[i][2] = static_cast<unsigned>(kStored[i]);
        buckets[slot] = &nodes[i];
    }
    unsigned map[8] = {0, 0, 0, 0, static_cast<unsigned>(kBuckets),
                       reinterpret_cast<unsigned>(buckets), 0, 0};

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kKeys) / sizeof(kKeys[0]); ++i) {
        void* const ra = nfs::net::FindByKey_852fd0(map, kKeys[i]);
        void* const rb = original(map, kKeys[i]);
        char what[64];
        snprintf(what, sizeof(what), "findbykey[%d]", kKeys[i]);
        bad += nfs::diff::CompareWords(what, &ra, &rb, sizeof(ra));
    }
    return bad;
}

int FindShiftedCase() {
    using Fn = unsigned NFS_THISCALL(void*, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x005dd930);

    static unsigned table[16][2];
    unsigned self[0x20];
    memset(self, 0, sizeof(self));
    for (unsigned i = 0; i < 16; ++i) {
        table[i][0] = 0u;
        table[i][1] = 0u;
    }
    // Ключи 3, 4 и 5 после сдвига; занятые гнёзда идут подряд, чтобы линейное
    // зондирование дошло до предела.
    table[3][0] = 3u;  table[3][1] = 0x33u;
    table[4][0] = 4u;  table[4][1] = 0x44u;
    table[5][0] = 5u;  table[5][1] = 0x55u;
    self[0x60 / 4] = 4u;            // сдвиг
    self[0x70 / 4] = 15u;           // маска
    self[0x74 / 4] = 3u;            // предел зондирования
    self[0x78 / 4] = reinterpret_cast<unsigned>(table);

    int bad = 0;
    for (unsigned key = 0; key < 8; ++key) {
        for (unsigned low = 0; low < 3; ++low) {
            const unsigned raw = (key << 4) | low;
            const unsigned ours =
                nfs::race::FindShifted_5dd930(self, raw);
            const unsigned theirs = original(self, raw);
            char what[64];
            snprintf(what, sizeof(what), "findshifted[%u,%u]", key, low);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }
    return bad;
}

int FindEntryCase() {
    using Fn = void*(const void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00607d40);

    // Строка таблицы: двадцать байт, +0 тег, +4 ключ, +8 полезное, +0x10 цепь.
    static unsigned char rows[8][20];
    memset(rows, 0, sizeof(rows));

    unsigned char table[0x20];
    memset(table, 0, sizeof(table));
    table[7] = 2;  // маска 3, четыре корзины
    *reinterpret_cast<unsigned*>(table + 0x10) =
        reinterpret_cast<unsigned>(rows);

    unsigned keys[6][4];
    for (unsigned i = 0; i < 6; ++i) {
        memset(keys[i], 0, sizeof(keys[i]));
        keys[i][2] = i;  // +0x8 -- то, чем выбирается корзина
    }

    // Корзина 1 занята ключом 1; корзина 2 -- цепь из двух строк, вторая из
    // которых хранит ключ 6 (в корзину не попадающий -- так и в игре).
    *reinterpret_cast<unsigned*>(rows[1] + 0) = 4u;
    *reinterpret_cast<unsigned*>(rows[1] + 4) =
        reinterpret_cast<unsigned>(keys[1]);
    *reinterpret_cast<unsigned*>(rows[1] + 8) = 0xb1b1b1b1u;

    *reinterpret_cast<unsigned*>(rows[2] + 0) = 7u;  // тег не 4 -- мимо
    *reinterpret_cast<unsigned*>(rows[2] + 4) =
        reinterpret_cast<unsigned>(keys[2]);
    *reinterpret_cast<unsigned*>(rows[2] + 0x10) =
        reinterpret_cast<unsigned>(rows[5]);
    *reinterpret_cast<unsigned*>(rows[5] + 0) = 4u;
    *reinterpret_cast<unsigned*>(rows[5] + 4) =
        reinterpret_cast<unsigned>(keys[2]);
    *reinterpret_cast<unsigned*>(rows[5] + 8) = 0xb5b5b5b5u;

    int bad = 0;
    for (unsigned i = 0; i < 6; ++i) {
        void* const ra = nfs::lua::FindEntry_607d40(table, keys[i]);
        void* const rb = original(table, keys[i]);
        char what[64];
        snprintf(what, sizeof(what), "findentry[%u]", i);
        bad += nfs::diff::CompareWords(what, &ra, &rb, sizeof(ra));
    }
    return bad;
}

int ReserveCase() {
    using Fn = void*(void*, int);
    Fn* const original = nfs::OriginalAt<Fn>(0x00605a60);

    static const int kCounts[] = {0, 1, 2, 5, -1, -3};
    static const int kStarts[] = {0, 8, 24, 40};

    int bad = 0;
    for (unsigned c = 0; c < sizeof(kCounts) / sizeof(kCounts[0]); ++c) {
        for (unsigned s = 0; s < sizeof(kStarts) / sizeof(kStarts[0]); ++s) {
            unsigned ourArena[32], theirArena[32];
            Poison(ourArena, sizeof(ourArena));
            Poison(theirArena, sizeof(theirArena));
            unsigned ourSelf[8], theirSelf[8];
            memset(ourSelf, 0, sizeof(ourSelf));
            memset(theirSelf, 0, sizeof(theirSelf));
            ourSelf[3] = reinterpret_cast<unsigned>(ourArena);
            ourSelf[2] = ourSelf[3] + static_cast<unsigned>(kStarts[s]);
            theirSelf[3] = reinterpret_cast<unsigned>(theirArena);
            theirSelf[2] = theirSelf[3] + static_cast<unsigned>(kStarts[s]);

            nfs::lua::Reserve_605a60(ourSelf, kCounts[c]);
            original(theirSelf, kCounts[c]);

            const unsigned ourCursor = ourSelf[2] - ourSelf[3];
            const unsigned theirCursor = theirSelf[2] - theirSelf[3];
            char what[64];
            snprintf(what, sizeof(what), "reserve[c%d,s%d]", kCounts[c],
                     kStarts[s]);
            bad += nfs::diff::CompareWords(what, &ourCursor, &theirCursor,
                                           sizeof(ourCursor));
            bad += nfs::diff::CompareWords(what, ourArena, theirArena,
                                           sizeof(ourArena));
        }
    }
    return bad;
}

int PushFlagCase() {
    using Fn = void*(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00605ef0);

    unsigned marker = 0;
    const void* const kValues[] = {nullptr, &marker};

    int bad = 0;
    for (unsigned v = 0; v < 2; ++v) {
        unsigned ourArena[8], theirArena[8];
        Poison(ourArena, sizeof(ourArena));
        Poison(theirArena, sizeof(theirArena));
        unsigned ourSelf[4] = {0, 0, reinterpret_cast<unsigned>(ourArena), 0};
        unsigned theirSelf[4] = {0, 0, reinterpret_cast<unsigned>(theirArena),
                                 0};
        nfs::lua::PushFlag_605ef0(ourSelf, kValues[v]);
        original(theirSelf, kValues[v]);
        const unsigned ourCursor = ourSelf[2] - reinterpret_cast<unsigned>(ourArena);
        const unsigned theirCursor =
            theirSelf[2] - reinterpret_cast<unsigned>(theirArena);
        char what[64];
        snprintf(what, sizeof(what), "pushflag[%u]", v);
        bad += nfs::diff::CompareWords(what, &ourCursor, &theirCursor,
                                       sizeof(ourCursor));
        bad += nfs::diff::CompareWords(what, ourArena, theirArena,
                                       sizeof(ourArena));
    }
    return bad;
}

int PositionOfCase() {
    using Fn = unsigned NFS_THISCALL(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00588d60);

    // Ссылки лежат на четыре байта выше самого узла: связь -- это узел+4, а
    // сам узел -- связь-4. Хвост замыкается на страж self+0x28.
    unsigned char self[0x40];
    memset(self, 0, sizeof(self));
    static unsigned char nodes[3][16];
    memset(nodes, 0, sizeof(nodes));

    char* const head = reinterpret_cast<char*>(self) + 0x2c;
    *reinterpret_cast<unsigned*>(head) =
        reinterpret_cast<unsigned>(nodes[0] + 4);
    *reinterpret_cast<unsigned*>(nodes[0] + 4) =
        reinterpret_cast<unsigned>(nodes[1] + 4);
    *reinterpret_cast<unsigned*>(nodes[1] + 4) =
        reinterpret_cast<unsigned>(nodes[2] + 4);
    *reinterpret_cast<unsigned*>(nodes[2] + 4) =
        reinterpret_cast<unsigned>(head);

    const void* const kWanted[] = {nodes[0], nodes[1], nodes[2], self, nullptr};
    int bad = 0;
    for (unsigned i = 0; i < 5; ++i) {
        const unsigned ours = nfs::frontend::PositionOf_588d60(self, kWanted[i]);
        const unsigned theirs = original(self, kWanted[i]);
        char what[64];
        snprintf(what, sizeof(what), "positionof[%u]", i);
        bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
    }

    // Пустой список: голова показывает прямо на стража.
    *reinterpret_cast<unsigned*>(head) = reinterpret_cast<unsigned>(head);
    const unsigned ours = nfs::frontend::PositionOf_588d60(self, nodes[0]);
    const unsigned theirs = original(self, nodes[0]);
    bad += nfs::diff::CompareWords("positionof empty", &ours, &theirs,
                                   sizeof(ours));
    return bad;
}

int FirstPayloadCase() {
    using Fn = void* NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00586d90);

    unsigned char self[0x40];
    unsigned char owner[0x20];
    unsigned char entry[0x20];
    int bad = 0;
    for (unsigned shape = 0; shape < 4; ++shape) {
        memset(self, 0, sizeof(self));
        memset(owner, 0, sizeof(owner));
        memset(entry, 0, sizeof(entry));

        // shape 0: +0x10 показывает на себя -- пусто.
        *reinterpret_cast<unsigned*>(self + 0x10) =
            reinterpret_cast<unsigned>(self + 0x10);
        if (shape >= 1) {
            *reinterpret_cast<unsigned*>(self + 0x10) = 0x11111111u;
        }
        if (shape >= 2) {
            *reinterpret_cast<unsigned*>(self + 0x24) =
                reinterpret_cast<unsigned>(owner);
        }
        if (shape >= 3) {
            *reinterpret_cast<unsigned*>(owner + 0xc) =
                reinterpret_cast<unsigned>(entry + 4);
        }
        void* const ra = nfs::frontend::FirstPayload_586d90(self);
        void* const rb = original(self);
        char what[64];
        snprintf(what, sizeof(what), "firstpayload[%u]", shape);
        bad += nfs::diff::CompareWords(what, &ra, &rb, sizeof(ra));
    }
    return bad;
}

int InsertCase() {
    using Fn = void(void**, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00824500);

    static const unsigned short kKeys[] = {50, 10, 90, 50, 0, 0xffff, 30};
    const unsigned n = sizeof(kKeys) / sizeof(kKeys[0]);

    unsigned char ourNodes[8][0x20];
    unsigned char theirNodes[8][0x20];
    memset(ourNodes, 0, sizeof(ourNodes));
    memset(theirNodes, 0, sizeof(theirNodes));
    void* ourHead = nullptr;
    void* theirHead = nullptr;

    int bad = 0;
    for (unsigned i = 0; i < n; ++i) {
        *reinterpret_cast<unsigned short*>(ourNodes[i] + 0x18) = kKeys[i];
        *reinterpret_cast<unsigned short*>(theirNodes[i] + 0x18) = kKeys[i];
        nfs::audio::Insert_824500(&ourHead, ourNodes[i]);
        original(&theirHead, theirNodes[i]);

        // Сравниваются не адреса, а форма списка: номера узлов вперёд и назад.
        unsigned ourShape[16], theirShape[16];
        for (unsigned k = 0; k < 16; ++k) { ourShape[k] = theirShape[k] = 0; }
        unsigned at = 0;
        for (void* p = ourHead; p != nullptr && at < 8;
             p = *reinterpret_cast<void**>(static_cast<char*>(p) + 8), ++at) {
            ourShape[at] = static_cast<unsigned>(
                (static_cast<unsigned char*>(p) - ourNodes[0]) / 0x20);
            void* const back =
                *reinterpret_cast<void**>(static_cast<char*>(p) + 0x10);
            ourShape[8 + at] =
                back == nullptr
                    ? 0xffu
                    : static_cast<unsigned>(
                          (static_cast<unsigned char*>(back) - ourNodes[0]) /
                          0x20);
        }
        at = 0;
        for (void* p = theirHead; p != nullptr && at < 8;
             p = *reinterpret_cast<void**>(static_cast<char*>(p) + 8), ++at) {
            theirShape[at] = static_cast<unsigned>(
                (static_cast<unsigned char*>(p) - theirNodes[0]) / 0x20);
            void* const back =
                *reinterpret_cast<void**>(static_cast<char*>(p) + 0x10);
            theirShape[8 + at] =
                back == nullptr
                    ? 0xffu
                    : static_cast<unsigned>(
                          (static_cast<unsigned char*>(back) - theirNodes[0]) /
                          0x20);
        }
        char what[64];
        snprintf(what, sizeof(what), "insert[%u]", i);
        bad += nfs::diff::CompareWords(what, ourShape, theirShape,
                                       sizeof(ourShape));
    }
    return bad;
}

int FindOrTakeCase() {
    using Fn = void* NFS_THISCALL(void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005dca40);

    unsigned marker[4] = {0, 0, 0, 0};
    void* const kValues[] = {&marker[0], &marker[1], &marker[2], &marker[3]};

    int bad = 0;
    for (unsigned count = 0; count <= 3; ++count) {
        unsigned ourRows[16], theirRows[16];
        Poison(ourRows, sizeof(ourRows));
        Poison(theirRows, sizeof(theirRows));
        memset(ourRows, 0, 3 * 16);
        memset(theirRows, 0, 3 * 16);
        unsigned ourSelf[0x20], theirSelf[0x20];
        memset(ourSelf, 0, sizeof(ourSelf));
        memset(theirSelf, 0, sizeof(theirSelf));
        ourSelf[0] = count;
        theirSelf[0] = count;
        ourSelf[0x3c / 4] = reinterpret_cast<unsigned>(ourRows);
        theirSelf[0x3c / 4] = reinterpret_cast<unsigned>(theirRows);

        for (unsigned step = 0; step < 4; ++step) {
            void* const ra =
                nfs::race::FindOrTake_5dca40(ourSelf, kValues[step % 4]);
            void* const rb = original(theirSelf, kValues[step % 4]);
            const unsigned oa = Offset(ourRows, ra);
            const unsigned ob = Offset(theirRows, rb);
            char what[64];
            snprintf(what, sizeof(what), "findortake[c%u,s%u]", count, step);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
            // Содержимое строк сравнивается по номеру записанного значения.
            unsigned ourSlots[4], theirSlots[4];
            for (unsigned r = 0; r < 4; ++r) {
                ourSlots[r] = Offset(marker, reinterpret_cast<void*>(
                                                 ourRows[r * 4]));
                theirSlots[r] = Offset(marker, reinterpret_cast<void*>(
                                                   theirRows[r * 4]));
            }
            bad += nfs::diff::CompareWords(what, ourSlots, theirSlots,
                                           sizeof(ourSlots));
        }
    }
    return bad;
}

int LookupPairCase() {
    using Fn = float(unsigned, unsigned);
    Fn* const original = nfs::OriginalAt<Fn>(0x006cb190);

    // Таблица настоящая, из образа: первые её строки и заведомо отсутствующая
    // пара. Читается она, а не подставленная.
    struct Row { unsigned first; unsigned second; float value; };
    const Row* const rows = reinterpret_cast<const Row*>(0x008faf20u);

    int bad = 0;
    for (unsigned i = 0; i < 8 && rows[i].first != 0u; ++i) {
        float ours = nfs::render::LookupPair_6cb190(rows[i].first,
                                                     rows[i].second);
        float theirs = original(rows[i].first, rows[i].second);
        char what[64];
        snprintf(what, sizeof(what), "lookuppair hit[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);

        ours = nfs::render::LookupPair_6cb190(rows[i].first, 0xdeadu);
        theirs = original(rows[i].first, 0xdeadu);
        snprintf(what, sizeof(what), "lookuppair half[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    static const unsigned kMiss[][2] = {{0u, 0u}, {1u, 1u}, {0xffffu, 0xffffu}};
    for (unsigned i = 0; i < 3; ++i) {
        const float ours =
            nfs::render::LookupPair_6cb190(kMiss[i][0], kMiss[i][1]);
        const float theirs = original(kMiss[i][0], kMiss[i][1]);
        char what[64];
        snprintf(what, sizeof(what), "lookuppair miss[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

// ---------------------------------------------------------- аксессоры

int AccessorsCase() {
    int bad = 0;
    char what[64];

    // 0x0045F150 -- расстояние между двумя курсорами.
    {
        using Fn = unsigned(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0045f150);
        static const unsigned kPairs[][2] = {
            {0u, 0u}, {0x100u, 0x180u}, {0x180u, 0x100u}, {0u, 0xffffffffu}};
        for (unsigned i = 0; i < 4; ++i) {
            unsigned self[0x10];
            memset(self, 0, sizeof(self));
            self[0x18 / 4] = kPairs[i][0];
            self[0x2c / 4] = kPairs[i][1];
            const unsigned ours = nfs::memory::bCountFreeSlots(self);
            const unsigned theirs = original(self);
            snprintf(what, sizeof(what), "span45f150[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // 0x00460AF0 -- размер, лежащий перед блоком.
    {
        using Fn = unsigned(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00460af0);
        unsigned block[4] = {0x1234u, 0u, 0u, 0u};
        const void* const kBlocks[] = {nullptr, &block[1], &block[2]};
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned ours = nfs::memory::bGetMallocSize(kBlocks[i]);
            const unsigned theirs = original(kBlocks[i]);
            snprintf(what, sizeof(what), "sizebefore[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
        // 0x005C5700 -- голый jmp сюда же; та же реализация встаёт на его адрес.
        Fn* const relay = nfs::OriginalAt<Fn>(0x005c5700);
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned ours = nfs::memory::bGetMallocSize(kBlocks[i]);
            const unsigned theirs = relay(kBlocks[i]);
            snprintf(what, sizeof(what), "sizebefore via 5c5700[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // 0x00739850 -- строка за указателем 0x009B09BC.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00739850);
        static unsigned char arena[64];
        const unsigned saved = Word(0x009b09bcu);
        Word(0x009b09bcu) = reinterpret_cast<unsigned>(arena);
        static const unsigned short kIndexes[] = {0u, 1u, 7u, 0xffffu};
        for (unsigned i = 0; i < 4; ++i) {
            unsigned char self[0x20];
            memset(self, 0, sizeof(self));
            *reinterpret_cast<unsigned short*>(self + 8) = kIndexes[i];
            const unsigned oa = Offset(arena,
                                       nfs::frontend::RowAt_739850(self));
            const unsigned ob = Offset(arena, original(self));
            snprintf(what, sizeof(what), "rowat739850[%u]", i);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
        }
        Word(0x009b09bcu) = saved;
    }

    // 0x006515D0 и его близнец 0x0046BFD0.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x006515d0);
        Fn* const twin = nfs::OriginalAt<Fn>(0x0046bfd0);
        unsigned self[0x10];
        memset(self, 0, sizeof(self));
        self[0] = 0xaaaaaaaau;
        self[0x2c / 4] = 0xbbbbbbbbu;
        unsigned ours[4], theirs[4], twins[4];
        Poison(ours, sizeof(ours));
        Poison(theirs, sizeof(theirs));
        Poison(twins, sizeof(twins));
        nfs::math::PairOut_6515d0(self, ours);
        original(self, theirs);
        twin(self, twins);
        bad += nfs::diff::CompareWords("pairout", ours, theirs, sizeof(ours));
        bad += nfs::diff::CompareWords("pairout twin 46bfd0", ours, twins,
                                       sizeof(ours));
    }

    // 0x00516E30 -- сдвиг пары.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00516e30);
        unsigned values[3] = {0, 0, 0};
        unsigned ourSelf[0x10], theirSelf[0x10];
        memset(ourSelf, 0, sizeof(ourSelf));
        memset(theirSelf, 0, sizeof(theirSelf));
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned oa =
                Offset(values, nfs::frontend::Push18_516e30(ourSelf, &values[i]));
            const unsigned ob = Offset(values, original(theirSelf, &values[i]));
            snprintf(what, sizeof(what), "push18[%u]", i);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
            bad += nfs::diff::CompareWords(what, ourSelf, theirSelf,
                                           sizeof(ourSelf));
        }
    }

    // 0x0041ACE0 -- очистка +0x74 у объекта из 0x0090D8E4.
    {
        using Fn = void*();
        Fn* const original = nfs::OriginalAt<Fn>(0x0041ace0);
        const unsigned saved = Word(0x0090d8e4u);
        for (unsigned shape = 0; shape < 2; ++shape) {
            unsigned ourTarget[0x40], theirTarget[0x40];
            Poison(ourTarget, sizeof(ourTarget));
            Poison(theirTarget, sizeof(theirTarget));

            Word(0x0090d8e4u) =
                shape == 0 ? 0u : reinterpret_cast<unsigned>(ourTarget);
            void* const ra = nfs::ai::ClearField74_41ace0();
            Word(0x0090d8e4u) =
                shape == 0 ? 0u : reinterpret_cast<unsigned>(theirTarget);
            void* const rb = original();

            const unsigned oa = Offset(ourTarget, ra);
            const unsigned ob = Offset(theirTarget, rb);
            snprintf(what, sizeof(what), "clearfield74[%u]", shape);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
            bad += nfs::diff::CompareWords(what, ourTarget, theirTarget,
                                           sizeof(ourTarget));
        }
        Word(0x0090d8e4u) = saved;
    }

    // 0x008371A0 -- девятый бит слова +0xF8.
    {
        using Fn = unsigned(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x008371a0);
        unsigned object[0x40];
        memset(object, 0, sizeof(object));
        const void* const holder = &object;
        static const unsigned kWords[] = {0u, 0x200u, 0xfffffdffu,
                                          0xffffffffu, 0x100u};
        for (unsigned i = 0; i < 5; ++i) {
            object[0xf8 / 4] = kWords[i];
            const unsigned ours = nfs::net::Bit9_8371a0(&holder);
            const unsigned theirs = original(&holder);
            snprintf(what, sizeof(what), "bit9[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // 0x00626D70 -- байт +0x280 под знаковым счётчиком +0x268.
    {
        using Fn = unsigned char NFS_THISCALL(const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00626d70);
        static const int kCounters[] = {-1, 0, 1, -0x7fffffff - 1, 0x7fffffff};
        unsigned char self[0x300];
        for (unsigned i = 0; i < 5; ++i) {
            memset(self, 0, sizeof(self));
            *reinterpret_cast<int*>(self + 0x268) = kCounters[i];
            self[0x280] = 0xa7;
            const unsigned char ours = nfs::message::Flag280_626d70(self);
            const unsigned char theirs = original(self);
            snprintf(what, sizeof(what), "flag280[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // 0x0056D720 -- гнездо +0x12, беззнаковая граница 0x96.
    {
        using Fn = void* NFS_THISCALL(void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x0056d720);
        static unsigned char self[0x400];
        static const unsigned kIndexes[] = {0u, 1u, 0x95u, 0x96u, 0x97u,
                                            0xffffffffu};
        for (unsigned i = 0; i < 6; ++i) {
            const unsigned oa =
                Offset(self, nfs::frontend::SlotAt12_56d720(self, kIndexes[i]));
            const unsigned ob = Offset(self, original(self, kIndexes[i]));
            snprintf(what, sizeof(what), "slotat12[%u]", i);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
        }
    }

    // 0x006CA110 -- занято ли гнездо массива +0x4470.
    {
        using Fn = unsigned NFS_THISCALL(void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x006ca110);
        static unsigned self[(0x4470 / 4) + 16];
        memset(self, 0, sizeof(self));
        self[(0x4470 / 4) + 2] = 0x1234u;
        for (unsigned i = 0; i < 5; ++i) {
            const unsigned ours = nfs::init::SlotTaken_6ca110(self, i);
            const unsigned theirs = original(self, i);
            snprintf(what, sizeof(what), "slottaken[%u]", i);
            bad += nfs::diff::CompareWords(what, &ours, &theirs, sizeof(ours));
        }
    }

    // 0x00627860 -- сброс четырёх слов вокруг источника.
    {
        using Fn = unsigned NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00627860);
        unsigned source = 0;
        unsigned ourSelf[0x10], theirSelf[0x10];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned ours = nfs::world::Reset14_627860(ourSelf, &source);
        const unsigned theirs = original(theirSelf, &source);
        bad += nfs::diff::CompareWords("reset14 ret", &ours, &theirs,
                                       sizeof(ours));
        bad += nfs::diff::CompareWords("reset14", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x0083E460 -- счётчик +0xC и знаковое сравнение с нулём.
    {
        using Fn = unsigned(void*, int);
        Fn* const original = nfs::OriginalAt<Fn>(0x0083e460);
        static const int kStarts[] = {-2, -1, 0, 1, 0x7fffffff};
        static const int kRaise[] = {0, 1, 2, -1};
        for (unsigned s = 0; s < 5; ++s) {
            for (unsigned r = 0; r < 4; ++r) {
                unsigned ourSelf[8], theirSelf[8];
                memset(ourSelf, 0, sizeof(ourSelf));
                memset(theirSelf, 0, sizeof(theirSelf));
                *reinterpret_cast<int*>(ourSelf + 3) = kStarts[s];
                *reinterpret_cast<int*>(theirSelf + 3) = kStarts[s];
                const unsigned ours =
                    nfs::net::Retain_83e460(ourSelf, kRaise[r]);
                const unsigned theirs = original(theirSelf, kRaise[r]);
                snprintf(what, sizeof(what), "retain[%u,%u]", s, r);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof(ours));
                bad += nfs::diff::CompareWords(what, ourSelf, theirSelf,
                                               sizeof(ourSelf));
            }
        }
    }

    // 0x0056F180 -- обе половины маски заняты?
    {
        using Fn = unsigned NFS_THISCALL(void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x0056f180);
        static const unsigned kHeld[] = {0u, 0xffffffffu, 0x0001ffffu,
                                         0xffff0000u, 0x0000ffffu};
        static const unsigned kMasks[] = {0u, 0xffffffffu, 0x00010001u,
                                          0xffff0000u, 0x0000ffffu};
        for (unsigned h = 0; h < 5; ++h) {
            for (unsigned m = 0; m < 5; ++m) {
                unsigned self[8];
                memset(self, 0, sizeof(self));
                self[3] = kHeld[h];
                const unsigned ours =
                    nfs::frontend::BothHalves_56f180(self, kMasks[m]);
                const unsigned theirs = original(self, kMasks[m]);
                snprintf(what, sizeof(what), "bothhalves[%u,%u]", h, m);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof(ours));
            }
        }
    }

    // 0x006FF320 -- сравнение со словом +0x8 объекта из 0x00992230.
    {
        using Fn = unsigned char(unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x006ff320);
        const unsigned saved = Word(0x00992230u);
        static unsigned root[0x40];
        static unsigned held[0x10];
        memset(root, 0, sizeof(root));
        memset(held, 0, sizeof(held));
        held[2] = 0x2468u;
        for (unsigned shape = 0; shape < 3; ++shape) {
            root[0x88 / 4] = shape == 2 ? reinterpret_cast<unsigned>(held) : 0u;
            Word(0x00992230u) =
                shape == 0 ? 0u : reinterpret_cast<unsigned>(root);
            for (unsigned v = 0; v < 2; ++v) {
                const unsigned value = v == 0 ? 0x2468u : 0x1357u;
                const unsigned char ours = nfs::audio::Speech_Manager_IsCopSpeechPlaying(value);
                const unsigned char theirs = original(value);
                snprintf(what, sizeof(what), "iscurrent[%u,%u]", shape, v);
                bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                               sizeof(ours));
            }
        }
        Word(0x00992230u) = saved;
    }
    return bad;
}

// ------------------------------------------------------- конструкторы

int ConstructorsCase() {
    int bad = 0;

    // 0x006EEB40. Счётчик 0x00988EB8 живой: между половинами пары он
    // возвращается на место, иначе сравнивались бы разные вызовы.
    {
        using Fn = void* NFS_THISCALL(void*, const void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x006eeb40);
        unsigned source[4] = {0x5a5a5a5au, 0, 0, 0};
        unsigned ourSelf[8], theirSelf[8];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned saved = Word(0x00988eb8u);
        Word(0x00988eb8u) = 0x1000u;
        const unsigned oa =
            Offset(ourSelf, nfs::sim::Construct_6eeb40(ourSelf, source));
        const unsigned ourCounter = Word(0x00988eb8u);
        Word(0x00988eb8u) = 0x1000u;
        const unsigned ob = Offset(theirSelf, original(theirSelf, source));
        const unsigned theirCounter = Word(0x00988eb8u);
        Word(0x00988eb8u) = saved;
        bad += nfs::diff::CompareWords("ctor6eeb40 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor6eeb40", ourSelf, theirSelf,
                                       sizeof(ourSelf));
        bad += nfs::diff::CompareWords("ctor6eeb40 counter", &ourCounter,
                                       &theirCounter, sizeof(ourCounter));
    }

    // 0x006253D0.
    {
        using Fn = void* NFS_THISCALL(void*, void*, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x006253d0);
        unsigned payload = 0;
        for (unsigned flag = 0; flag < 3; ++flag) {
            const unsigned value = flag == 2 ? 0x1234ff00u : flag;
            unsigned ourSelf[8], theirSelf[8];
            Poison(ourSelf, sizeof(ourSelf));
            Poison(theirSelf, sizeof(theirSelf));
            const unsigned oa = Offset(
                ourSelf,
                nfs::audio::Construct_6253d0(ourSelf, &payload, value));
            const unsigned ob =
                Offset(theirSelf, original(theirSelf, &payload, value));
            char what[64];
            snprintf(what, sizeof(what), "ctor6253d0[%u]", flag);
            bad += nfs::diff::CompareWords(what, &oa, &ob, sizeof(oa));
            bad += nfs::diff::CompareWords(what, ourSelf, theirSelf,
                                           sizeof(ourSelf));
        }
    }

    // 0x00623A90.
    {
        using Fn = void* NFS_THISCALL(void*, void*, unsigned, unsigned);
        Fn* const original = nfs::OriginalAt<Fn>(0x00623a90);
        unsigned payload = 0;
        unsigned ourSelf[16], theirSelf[16];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned oa = Offset(
            ourSelf, nfs::message::Construct_623a90(ourSelf, &payload,
                                                    0x11112222u, 0x33334444u));
        const unsigned ob = Offset(
            theirSelf,
            original(theirSelf, &payload, 0x11112222u, 0x33334444u));
        bad += nfs::diff::CompareWords("ctor623a90 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor623a90", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x0056C9F0.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x0056c9f0);
        unsigned ourSelf[24], theirSelf[24];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned oa =
            Offset(ourSelf, nfs::frontend::Construct_56c9f0(ourSelf));
        const unsigned ob = Offset(theirSelf, original(theirSelf));
        bad += nfs::diff::CompareWords("ctor56c9f0 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor56c9f0", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x004B0C50. +0x20 не пишется -- заполнитель обязан уцелеть у обоих.
    {
        using Fn = void* NFS_THISCALL(void*, void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x004b0c50);
        unsigned owner = 0;
        unsigned ourSelf[32], theirSelf[32];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned oa =
            Offset(ourSelf, nfs::audio::cStichWrapper_cStichWrapper(ourSelf, &owner));
        const unsigned ob = Offset(theirSelf, original(theirSelf, &owner));
        bad += nfs::diff::CompareWords("ctor4b0c50 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor4b0c50", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x006C0A30.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x006c0a30);
        unsigned ourSelf[40], theirSelf[40];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned oa =
            Offset(ourSelf, nfs::render::Reset_6c0a30(ourSelf));
        const unsigned ob = Offset(theirSelf, original(theirSelf));
        bad += nfs::diff::CompareWords("reset6c0a30 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("reset6c0a30", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x00449320 и 0x00409E60: обе кладут шаблон из 0x008A2FB4.
    {
        using CtorFn = nfs::world::Construct_449320Fn;
        using PlainFn = void NFS_THISCALL(void*);
        CtorFn* const ctor = nfs::OriginalAt<CtorFn>(0x00449320);
        PlainFn* const plain = nfs::OriginalAt<PlainFn>(0x00409e60);

        unsigned owner = 0;
        const unsigned rawWord = reinterpret_cast<unsigned>(&owner);
        unsigned ourSelf[24], theirSelf[24];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned oa =
            Offset(ourSelf, nfs::world::Construct_449320(ourSelf, rawWord));
        const unsigned ob = Offset(theirSelf, ctor(theirSelf, rawWord));
        bad += nfs::diff::CompareWords("ctor449320 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor449320", ourSelf, theirSelf,
                                       sizeof(ourSelf));

        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        nfs::ai::Construct_409e60(ourSelf);
        plain(theirSelf);
        bad += nfs::diff::CompareWords("ctor409e60", ourSelf, theirSelf,
                                       sizeof(ourSelf));
    }

    // 0x005BC050. Серийный номер из 0x008F56C4 -- та же оговорка, что и выше.
    {
        using Fn = void* NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x005bc050);
        unsigned ourSelf[32], theirSelf[32];
        Poison(ourSelf, sizeof(ourSelf));
        Poison(theirSelf, sizeof(theirSelf));
        const unsigned saved = Word(0x008f56c4u);
        Word(0x008f56c4u) = 0x2000u;
        const unsigned oa =
            Offset(ourSelf, nfs::frontend::Construct_5bc050(ourSelf));
        const unsigned ourSerial = Word(0x008f56c4u);
        Word(0x008f56c4u) = 0x2000u;
        const unsigned ob = Offset(theirSelf, original(theirSelf));
        const unsigned theirSerial = Word(0x008f56c4u);
        Word(0x008f56c4u) = saved;
        bad += nfs::diff::CompareWords("ctor5bc050 ret", &oa, &ob, sizeof(oa));
        bad += nfs::diff::CompareWords("ctor5bc050", ourSelf, theirSelf,
                                       sizeof(ourSelf));
        bad += nfs::diff::CompareWords("ctor5bc050 serial", &ourSerial,
                                       &theirSerial, sizeof(ourSerial));
    }
    return bad;
}

// ------------------------------------------------------------- кольца

int RingsCase() {
    int bad = 0;
    char what[64];

    // 0x00642D70. Три формы: без владельца, с пустым кольцом и с кольцом из
    // трёх узлов.
    {
        using Fn = void NFS_THISCALL(void*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00642d70);
        for (unsigned shape = 0; shape < 3; ++shape) {
            unsigned ourSelf[0x100], theirSelf[0x100];
            Poison(ourSelf, sizeof(ourSelf));
            Poison(theirSelf, sizeof(theirSelf));
            unsigned ourOwner[4], theirOwner[4];
            memset(ourOwner, 0, sizeof(ourOwner));
            memset(theirOwner, 0, sizeof(theirOwner));
            static unsigned ourNodes[3][16], theirNodes[3][16];
            Poison(ourNodes, sizeof(ourNodes));
            Poison(theirNodes, sizeof(theirNodes));

            unsigned ourSentinel[4], theirSentinel[4];
            memset(ourSentinel, 0, sizeof(ourSentinel));
            memset(theirSentinel, 0, sizeof(theirSentinel));

            if (shape >= 1) {
                ourOwner[1] = reinterpret_cast<unsigned>(ourSentinel);
                theirOwner[1] = reinterpret_cast<unsigned>(theirSentinel);
                ourSentinel[0] = ourOwner[1];       // пустое кольцо
                theirSentinel[0] = theirOwner[1];
                ourSelf[0x270 / 4] = reinterpret_cast<unsigned>(ourOwner);
                theirSelf[0x270 / 4] = reinterpret_cast<unsigned>(theirOwner);
            }
            if (shape == 2) {
                ourSentinel[0] = reinterpret_cast<unsigned>(ourNodes[0]);
                theirSentinel[0] = reinterpret_cast<unsigned>(theirNodes[0]);
                for (unsigned i = 0; i < 3; ++i) {
                    ourNodes[i][0] =
                        i == 2 ? reinterpret_cast<unsigned>(ourSentinel)
                               : reinterpret_cast<unsigned>(ourNodes[i + 1]);
                    theirNodes[i][0] =
                        i == 2 ? reinterpret_cast<unsigned>(theirSentinel)
                               : reinterpret_cast<unsigned>(theirNodes[i + 1]);
                }
            }
            if (shape == 0) {
                ourSelf[0x270 / 4] = 0u;
                theirSelf[0x270 / 4] = 0u;
            }

            nfs::frontend::Reset_642d70(ourSelf);
            original(theirSelf);
            snprintf(what, sizeof(what), "reset642d70[%u] self", shape);
            bad += nfs::diff::CompareWords(what, ourSelf, theirSelf, 12);

            // Слово +0 узла -- указатель, и он у двух сторон разный по
            // построению; сверяются только те два поля, которые пишутся.
            unsigned ourFields[6], theirFields[6];
            for (unsigned i = 0; i < 3; ++i) {
                ourFields[i * 2 + 0] = ourNodes[i][0x1c / 4];
                ourFields[i * 2 + 1] = ourNodes[i][0x20 / 4];
                theirFields[i * 2 + 0] = theirNodes[i][0x1c / 4];
                theirFields[i * 2 + 1] = theirNodes[i][0x20 / 4];
            }
            snprintf(what, sizeof(what), "reset642d70[%u] nodes", shape);
            bad += nfs::diff::CompareWords(what, ourFields, theirFields,
                                           sizeof(ourFields));
        }
    }

    // 0x00503C00.
    {
        using Fn = void NFS_THISCALL(void*, const float*);
        Fn* const original = nfs::OriginalAt<Fn>(0x00503c00);
        static const float kValues[][3] = {
            {1.0f, 2.0f, 3.0f},
            {-0.0f, 0.0f, -1.0f},
            {1e20f, -1e-20f, 0.5f},
        };
        for (unsigned shape = 0; shape < 2; ++shape) {
            for (unsigned v = 0; v < 3; ++v) {
                unsigned ourSelf[8], theirSelf[8];
                memset(ourSelf, 0, sizeof(ourSelf));
                memset(theirSelf, 0, sizeof(theirSelf));
                static unsigned ourNodes[3][32], theirNodes[3][32];
                Poison(ourNodes, sizeof(ourNodes));
                Poison(theirNodes, sizeof(theirNodes));

                char* const ourSentinel =
                    reinterpret_cast<char*>(ourSelf) + 8;
                char* const theirSentinel =
                    reinterpret_cast<char*>(theirSelf) + 8;
                if (shape == 0) {
                    ourSelf[2] = reinterpret_cast<unsigned>(ourSentinel);
                    theirSelf[2] = reinterpret_cast<unsigned>(theirSentinel);
                } else {
                    ourSelf[2] = reinterpret_cast<unsigned>(ourNodes[0]);
                    theirSelf[2] = reinterpret_cast<unsigned>(theirNodes[0]);
                    for (unsigned i = 0; i < 3; ++i) {
                        ourNodes[i][0] =
                            i == 2 ? reinterpret_cast<unsigned>(ourSentinel)
                                   : reinterpret_cast<unsigned>(ourNodes[i + 1]);
                        theirNodes[i][0] =
                            i == 2
                                ? reinterpret_cast<unsigned>(theirSentinel)
                                : reinterpret_cast<unsigned>(theirNodes[i + 1]);
                    }
                }
                nfs::render::EmitterGroup_SetInheritVelocity(ourSelf, kValues[v]);
                original(theirSelf, kValues[v]);
                unsigned ourFields[9], theirFields[9];
                for (unsigned i = 0; i < 3; ++i) {
                    ourFields[i * 3 + 0] = ourNodes[i][0x60 / 4];
                    ourFields[i * 3 + 1] = ourNodes[i][0x64 / 4];
                    ourFields[i * 3 + 2] = ourNodes[i][0x68 / 4];
                    theirFields[i * 3 + 0] = theirNodes[i][0x60 / 4];
                    theirFields[i * 3 + 1] = theirNodes[i][0x64 / 4];
                    theirFields[i * 3 + 2] = theirNodes[i][0x68 / 4];
                }
                snprintf(what, sizeof(what), "broadcast[%u,%u]", shape, v);
                bad += nfs::diff::CompareWords(what, ourFields, theirFields,
                                               sizeof(ourFields));
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00401870, "UMath_Cross", CrossProductCase);
NFS_DIFF_CASE(0x004011c0, "MakePoint_4011c0", MakePointCase);
NFS_DIFF_CASE(0x007c5f30, "NativeWordProduct", MultiplyCase);
NFS_DIFF_CASE(0x007c79c0, "AllBytesEqual_7c79c0", AllBytesEqualCase);
NFS_DIFF_CASE(0x008244ac, "ReadBigEndian_8244ac", ReadBigEndianCase);
NFS_DIFF_CASE(0x0084c110, "CompareClassed_84c110", CompareClassedCase);
NFS_DIFF_CASE(0x00401f50, "SameField4_401f50", SameField4Case);
NFS_DIFF_CASE(0x0045d9a0, "RandomBelow_45d9a0", RandomBelowCase);
NFS_DIFF_CASE(0x00515990, "CounterAsFloat_515990", CounterAsFloatCase);
NFS_DIFF_CASE(0x005b2d80, "PackClamped_5b2d80", PackClampedCase);
NFS_DIFF_CASE(0x007e9ef0, "ApplyFlags_7e9ef0", ApplyFlagsCase);
NFS_DIFF_CASE(0x00856d90, "Md5Reset_856d90", Md5ResetCase);
NFS_DIFF_CASE(0x00852fd0, "FindByKey_852fd0", FindByKeyCase);
NFS_DIFF_CASE(0x005dd930, "FindShifted_5dd930", FindShiftedCase);
NFS_DIFF_CASE(0x00607d40, "FindEntry_607d40", FindEntryCase);
NFS_DIFF_CASE(0x00605a60, "Reserve_605a60", ReserveCase);
NFS_DIFF_CASE(0x00605ef0, "PushFlag_605ef0", PushFlagCase);
NFS_DIFF_CASE(0x00588d60, "PositionOf_588d60", PositionOfCase);
NFS_DIFF_CASE(0x00586d90, "FirstPayload_586d90", FirstPayloadCase);
NFS_DIFF_CASE(0x00824500, "Insert_824500", InsertCase);
NFS_DIFF_CASE(0x005dca40, "FindOrTake_5dca40", FindOrTakeCase);
NFS_DIFF_CASE(0x006cb190, "LookupPair_6cb190", LookupPairCase);
NFS_DIFF_CASE(0x0045f150, "аксессоры партии 15", AccessorsCase);
NFS_DIFF_CASE(0x006eeb40, "конструкторы партии 15", ConstructorsCase);
NFS_DIFF_CASE(0x00642d70, "кольца партии 15", RingsCase);
