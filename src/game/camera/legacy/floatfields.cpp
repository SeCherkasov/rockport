#include "core/hook.h"
#include "core/original.h"

// Сеттеры одного float-поля, помечающие объект грязным, если значение
// действительно поменялось. Сорок шесть штук, по два на каждое поле —
// компилятор развернул шаблон свойства отдельно для каждого смещения.
//
// Сравнение здесь не такое, каким кажется. После `fucompp` MSVC проверяет
// `test ah,0x44` и прыгает по `jnp`: маска берёт C3 и C2, а не C3 и C0.
// Равенство даёт ровно один установленный бит (C3), то есть нечётность и
// PF=0 — переход СОСТОЯЛСЯ, запись флага пропущена. Неравенство даёт ноль
// битов, несравнимость (NaN) — два: в обоих случаях PF=1, переход не
// состоялся, флаг пишется. То есть флаг ставится, когда значения НЕ равны,
// и NaN считается изменением. Именно так это и записано ниже.
//
// Новое значение кладётся в поле как есть, без прохода через x87: оригинал
// переносит его целочисленным mov из стекового слота аргумента, и сигнальный
// NaN в нём остаётся сигнальным.

namespace nfs::camera {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
// Те же сеттеры, но втроём сразу: одна запись на каждое из трёх смещений,
// отстоящих друг от друга на 0x2C. Шаг 0x2C — это размер записи; такую же
// тройку записей чистит конструктор из fieldinit.cpp, и слово флага там
// лежит на +0x28 записи, ровно куда пишут и эти.
//
// Внутри записи участвуют два разных поля: одно пишется, другое читается для
// сравнения. Какое из них какое — у соседних функций одного класса по-разному,
// поэтому смещения заданы параметрами шаблона, а не зашиты.
//
// Правило сравнения то же, что выше: флаг ставится, когда значения не равны,
// и NaN считается изменением.

// Одно поле: записать и, если сравниваемое отличается, поднять флаг.
template <unsigned Store, unsigned Compare, unsigned Flag>
inline void WriteMarked(void* self, float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    const float previous = At<float>(self, Compare);
    At<unsigned>(self, Store) = bits;
    if (!(value == previous)) {
        At<unsigned short>(self, Flag) = 2;
    }
}

}  // namespace

template <unsigned S0, unsigned C0, unsigned F0, unsigned S1, unsigned C1,
          unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarked(void* self, float a, float b, float c) {
    WriteMarked<S0, C0, F0>(self, a);
    WriteMarked<S1, C1, F1>(self, b);
    WriteMarked<S2, C2, F2>(self, c);
}

template <>
__attribute__((noinline)) void NFS_THISCALL
WriteThreeMarked<0x8u, 0x0u, 0x28u, 0x34u, 0x2cu, 0x54u,
                 0x60u, 0x58u, 0x80u>(void* self, [[maybe_unused]] float a,
                                      [[maybe_unused]] float b,
                                      [[maybe_unused]] float c);

}  // namespace nfs::camera

NFS_BIND_CODE(0x00477b00, nfs::camera::WriteThreeMarked<0x90u, 0x88u, 0xb0u, 0xbcu, 0xb4u, 0xdcu, 0xe8u, 0xe0u, 0x108u>);
NFS_DIAGNOSTIC_CODE(0x00477b00, nfs::camera::WriteThreeMarked<0x90u, 0x88u, 0xb0u, 0xbcu, 0xb4u, 0xdcu, 0xe8u, 0xe0u, 0x108u>);
NFS_BIND_CODE(0x00649c50, nfs::camera::WriteThreeMarked<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00649c50, nfs::camera::WriteThreeMarked<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);
NFS_BIND_CODE(0x0046a420, nfs::camera::WriteThreeMarked<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0046a420, nfs::camera::WriteThreeMarked<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);

NFS_BIND_CODE(0x00649cb0, nfs::camera::WriteThreeMarked<0x8u, 0x0u, 0x28u, 0x34u, 0x2cu, 0x54u, 0x60u, 0x58u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00649cb0, nfs::camera::WriteThreeMarked<0x8u, 0x0u, 0x28u, 0x34u, 0x2cu, 0x54u, 0x60u, 0x58u, 0x80u>);
NFS_BIND_CODE(0x00649bf0, nfs::camera::WriteThreeMarked<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00649bf0, nfs::camera::WriteThreeMarked<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
NFS_BIND_CODE(0x0046a3c0, nfs::camera::WriteThreeMarked<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0046a3c0, nfs::camera::WriteThreeMarked<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
