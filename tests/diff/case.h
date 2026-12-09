#pragma once

// Один разбор: наша реализация против оригинальной, на одних и тех же данных.
//
// Проверка сильна ровно тем, чего не может дать чтение дизассемблера: она не
// зависит от того, правильно ли мы его прочли. Оригинал зовётся по адресу
// внутри разложенного образа, наша функция — по имени, ответы сравниваются
// побайтно. Так нашлось наложение в ChangeBasis, которое трижды не увидели
// глазами.
//
// Годится не всему подряд: функция оригинала не должна уходить за пределы
// образа (импорты не разрешены) и не должна трогать состояние игры, которого
// в стенде нет. Данные подбирает сам разбор — и обязан подбирать их так,
// чтобы через функцию прошли все её ветки, включая вызов на месте, если
// оригинал такое допускает.

#include "core/target.h"

namespace nfs::diff {

// Тело разбора: печатает расхождения само и возвращает их число.
using Body = int (*)();

class Registration {
public:
    Registration(const char* name, Address address, Body body);

private:
    friend int RunAll();

    const char*   name_;
    Address       address_;
    Body          body_;
    Registration* next_;
};

// Прогнать все разборы. Возвращает общее число расхождений.
int RunAll();

// Сравнить два блока float побайтно — не по значению: -0.0 и 0.0 равны как
// числа и различны как ответы, а NaN не равен даже себе.
int CompareFloats(const char* what, const float* ours, const float* theirs,
                  unsigned count);

// То же для блока, который числами не является: индексы, указатели, слова.
int CompareWords(const char* what, const void* ours, const void* theirs,
                 unsigned bytes);

}  // namespace nfs::diff

#define NFS_DIFF_CONCAT_IMPL(a, b) a##b
#define NFS_DIFF_CONCAT(a, b) NFS_DIFF_CONCAT_IMPL(a, b)

// Объявить разбор функции по адресу оригинала.
//
//     NFS_DIFF_CASE(0x0045e1a0, "ChangeBasis", ChangeBasisCase);
#define NFS_DIFF_CASE(address, name, body)                      \
    static const ::nfs::diff::Registration                      \
        NFS_DIFF_CONCAT(g_nfs_diff_case_, __LINE__)((name), (address), (body))
