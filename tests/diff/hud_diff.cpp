#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для двух функций миникарты — единственных настоящих вычислений
// среди тридцати пяти подмен, которые бисект оставил под подозрением.
//
// Обе читаются глазами как совпадающие с оригиналом, и обе всё равно попадают
// сюда: ровно так же читались ChangeBasis и девять функций из scalar.cpp,
// прежде чем стенд показал в них расхождение. Смысл проверки в том, что она
// не зависит от того, верно ли мы прочли дизассемблер.
//
// Ни одна из двух не выходит за пределы образа и не трогает состояния игры,
// которого в стенде нет: ToViewSpace считает по трём полям вида, а
// ShiftAttachedRows ходит по объекту, который разбор строит сам, и пишет две
// глобали внутри образа.

namespace nfs::math {

void ToViewSpace(const float* point, float* result, const void* view);
void NFS_THISCALL ShiftAttachedRows(void* self, char reversed);

}  // namespace nfs::math

namespace {

// Обычное, переполняющее float, нулевое со знаком и то, чего нет: деление на
// поле вида идёт без проверки, поэтому ноль в делителе тоже обязан пройти.
const float kSeeds[] = {1.0f,    -1.0f,   0.0f,   -0.0f,
                        640.0f,  480.0f,  0.5f,   -0.5f,
                        1234.5f, -7.75f,  1e30f,  1e-30f,
                        __builtin_nanf(""), __builtin_inff(),
                        -__builtin_inff(), 3.25f};
constexpr unsigned kCount = sizeof kSeeds / sizeof kSeeds[0];

float Pick(unsigned seed, unsigned step) {
    return kSeeds[(seed + step * 5) % kCount];
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

int ToViewSpaceCase() {
    using Fn = void(const float*, float*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x00567510);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        alignas(8) unsigned char view[0x100];
        memset(view, 0, sizeof view);
        At<float>(view, 0xac) = Pick(seed, 0);
        At<float>(view, 0xb0) = Pick(seed, 1);
        At<float>(view, 0xb4) = Pick(seed, 2);

        const float point[2] = {Pick(seed, 3), Pick(seed, 4)};

        float ours[2] = {0.0f, 0.0f};
        float theirs[2] = {0.0f, 0.0f};
        original(point, theirs, view);
        nfs::math::ToViewSpace(point, ours, view);

        char what[48];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 2);
    }
    return bad;
}

// Объект, по которому ходит ShiftAttachedRows. Пять полей держат указатели на
// промежуточные, у каждого промежуточного на 0x2c — указатель на лист, и шаг
// прибавляется к float на 0x1c каждого листа. Шестое поле, 0x90, вдобавок
// получает в лист на 0x20 слово из 0xbc.
struct Leaf {
    alignas(8) unsigned char bytes[0x40];
};

struct Mid {
    alignas(8) unsigned char bytes[0x40];
};

struct Object {
    alignas(8) unsigned char bytes[0x100];
    Mid  mid[5];
    Leaf leaf[5];
};

const unsigned kSlots[5] = {0x3c, 0x40, 0x44, 0x48, 0x90};

void Build(Object& object, unsigned seed) {
    memset(&object, 0, sizeof object);
    for (unsigned index = 0; index < 5; ++index) {
        At<float>(&object.leaf[index], 0x1c) = Pick(seed, index);
        At<unsigned>(&object.leaf[index], 0x20) = 0xabadcafeu;
        At<void*>(&object.mid[index], 0x2c) = &object.leaf[index];
        At<void*>(object.bytes, kSlots[index]) = &object.mid[index];
    }
    At<float>(object.bytes, 0xb8) = Pick(seed, 5);
    At<unsigned>(object.bytes, 0xbc) = 0x1234u + seed;
}

int SameObject(unsigned seed, char reversed, const Object& ours,
               const Object& theirs) {
    int bad = 0;
    char what[64];

    snprintf(what, sizeof what, "набор %u, флаг %d, своё поле", seed, reversed);
    bad += nfs::diff::CompareFloats(
        what, reinterpret_cast<const float*>(ours.bytes + 0xb8),
        reinterpret_cast<const float*>(theirs.bytes + 0xb8), 1);

    for (unsigned index = 0; index < 5; ++index) {
        snprintf(what, sizeof what, "набор %u, флаг %d, лист %u", seed,
                 reversed, index);
        bad += nfs::diff::CompareFloats(
            what, reinterpret_cast<const float*>(ours.leaf[index].bytes + 0x1c),
            reinterpret_cast<const float*>(theirs.leaf[index].bytes + 0x1c), 1);
    }

    snprintf(what, sizeof what, "набор %u, флаг %d, слово в листе", seed,
             reversed);
    bad += nfs::diff::CompareWords(what, ours.leaf[4].bytes + 0x20,
                                   theirs.leaf[4].bytes + 0x20, 4);
    return bad;
}

int ShiftAttachedRowsCase() {
    using Fn = void NFS_THISCALL(void*, char);
    Fn* const original = nfs::OriginalAt<Fn>(0x005678a0);

    // Две глобали, которые функция ставит вместе с шагом: направление, в
    // котором едет вызывающий. Их сравнение здесь такое же несущее, как
    // сравнение полей: именно ими двигается миникарта.
    unsigned* const first = reinterpret_cast<unsigned*>(0x0091cf04);
    unsigned* const second = reinterpret_cast<unsigned*>(0x0091cf0c);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        for (int flag = 0; flag < 2; ++flag) {
            const char reversed = static_cast<char>(flag);

            Object ours;
            Object theirs;
            Build(ours, seed);
            Build(theirs, seed);

            original(&theirs, reversed);
            const unsigned theirsFirst = *first;
            const unsigned theirsSecond = *second;

            nfs::math::ShiftAttachedRows(&ours, reversed);
            const unsigned oursFirst = *first;
            const unsigned oursSecond = *second;

            char what[64];
            snprintf(what, sizeof what, "набор %u, флаг %d, глобаль 0x91cf04",
                     seed, flag);
            bad += nfs::diff::CompareWords(what, &oursFirst, &theirsFirst, 4);
            snprintf(what, sizeof what, "набор %u, флаг %d, глобаль 0x91cf0c",
                     seed, flag);
            bad += nfs::diff::CompareWords(what, &oursSecond, &theirsSecond, 4);

            bad += SameObject(seed, reversed, ours, theirs);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00567510, "ToViewSpace", ToViewSpaceCase);
NFS_DIFF_CASE(0x005678a0, "ShiftAttachedRows", ShiftAttachedRowsCase);
