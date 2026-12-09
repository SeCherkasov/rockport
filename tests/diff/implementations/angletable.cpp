#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"

// 0x00462A10 -- синус и косинус одного угла, взятые из таблицы 0x008ECD78 с
// линейной добивкой между соседними отсчётами.
//
// Что там лежит, доказано побайтно: 512 знаковых полуслов, k-е равно
// round(0x7FFF * sin(2*pi*k / 512)), плюс сторожевой нулевой отсчёт по
// индексу 512, до которого добирается сосед последнего. Оборот занимает
// 0x10000 единиц угла, поэтому старшие девять бит дают отсчёт, младшие семь --
// долю до следующего.
//
// Оба удвоения (0x00462A2B и 0x00462A30) поднимают амплитуду до 0xFFFE, то
// есть ответ -- то же самое в 16.16: единице отвечает 0x10000. Второй ответ
// считается от угла, сдвинутого на 0x4000, то есть на четверть оборота, и
// потому является косинусом первого.
//
// Целых чисел здесь и хватает: ни одной инструкции сопроцессора в теле нет.

namespace nfs::dead {
namespace {

inline int TableEntry(unsigned index) {
    return *reinterpret_cast<const short*>(::nfs::Opaque(NFS_AT(data_008ECD78)) + index * 2u);
}

inline int SampleQ16(unsigned angle) {
    const unsigned wrapped = angle & 0xffffu;
    const unsigned slot = wrapped >> 7;
    const int low = TableEntry(slot) * 2;
    const int high = TableEntry(slot + 1u) * 2;
    const int fraction = static_cast<int>((wrapped & 0x7fu) << 9);
    return (((high - low) * fraction) >> 16) + low;
}

}  // namespace

void SineAndCosineQ16_462a10(int* sine, int* cosine, int angle) {
    *sine = SampleQ16(static_cast<unsigned>(angle));
    *cosine = SampleQ16(static_cast<unsigned>(angle) + 0x4000u);
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x00462a10, nfs::dead::SineAndCosineQ16_462a10);
NFS_DIAGNOSTIC_CODE(0x00462a10, nfs::dead::SineAndCosineQ16_462a10);
