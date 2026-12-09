#include "case.h"
#include "core/original.h"
#include "twin.h"

// 0x005DE810 -- распаковка десятичного числа из одного полуслова.
//
// Разбор перебирает **все** 65 536 значений, и это здесь не роскошь, а
// единственный честный набор: вход у функции ровно шестнадцать бит, ветвей у
// неё две (умножение и деление), а цикл степени крутится от нуля до
// шестнадцати раз. Перебор проходит каждую пару «мантисса, порядок» по одному
// разу и заодно накрывает переполнение множителя: при порядке десять и выше
// 10^N в слово не влезает, оригинал заворачивается молча, и совпасть с ним
// можно только заворачиваясь так же.
//
// Ответ снимается во всю ширину регистра: оригинал кончается на `fidiv` и
// `fimul`, то есть отдаёт неокруглённое, и сужение до `float` погасило бы
// именно то расхождение, ради которого проверка ставится.

namespace nfs::attrib {
long double NFS_THISCALL UnpackDecimal_5de810(const void* self);
}  // namespace nfs::attrib

namespace {

using Fn = long double NFS_THISCALL(const void* self);

int PackedDecimalCase() {
    Fn* const theirs = reinterpret_cast<Fn*>(0x005de810u);
    int mismatches = 0;
    for (unsigned value = 0; value < 0x10000u; ++value) {
        const unsigned short packed = static_cast<unsigned short>(value);
        unsigned short ourWord = packed;
        unsigned short theirWord = packed;
        const long double ours = nfs::attrib::UnpackDecimal_5de810(&ourWord);
        const long double theirAnswer = theirs(&theirWord);
        mismatches +=
            nfs::diff::CompareWideOne("unpack", value, ours, theirAnswer);
        // Функция читает и не пишет: полуслово обязано остаться прежним.
        mismatches += nfs::diff::CompareWords("unpack.word", &ourWord,
                                              &theirWord, sizeof ourWord);
    }
    return mismatches;
}

}  // namespace

NFS_DIFF_CASE(0x005de810, "UnpackDecimal_5de810", PackedDecimalCase);
