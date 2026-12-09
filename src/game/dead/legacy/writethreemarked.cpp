#include "core/hook.h"
#include "core/original.h"

namespace nfs::dead {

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
// Three fields are spread over the three writers. The owner is not touched
// here: it arrives in ecx from our own caller and is handed on the same way,
// which is why this shape is thiscall with a single argument rather than a
// free function -- written any other way the owner would be dropped in
// passing.
//
// The writer is named by its own nine parameters and not by a pointer to it.
// A pointer would spell the instantiation `SpreadThreeFields<&WriteThreeMarked
// <...>>`, and one name would then hold the other whole: `make abi` looked the
// inner one up, found both, and reported that WriteThreeMarked takes its
// arguments off the stack two different ways at once.
template <unsigned S0, unsigned C0, unsigned F0, unsigned S1, unsigned C1,
          unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL SpreadThreeFields(void* self, const float* source) {
    WriteThreeMarked<S0, C0, F0, S1, C1, F1, S2, C2, F2>(
        self, source[0], source[1], source[2]);
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x00477bf0, nfs::dead::WriteThreeMarked<0x8cu, 0x94u, 0xb0u, 0xb8u, 0xc0u, 0xdcu, 0xe4u, 0xecu, 0x108u>);
NFS_DIAGNOSTIC_CODE(0x00477bf0, nfs::dead::WriteThreeMarked<0x8cu, 0x94u, 0xb0u, 0xb8u, 0xc0u, 0xdcu, 0xe4u, 0xecu, 0x108u>);
NFS_BIND_CODE(0x00477a10, nfs::dead::WriteThreeMarked<0x88u, 0x90u, 0xb0u, 0xb4u, 0xbcu, 0xdcu, 0xe0u, 0xe8u, 0x108u>);
NFS_DIAGNOSTIC_CODE(0x00477a10, nfs::dead::WriteThreeMarked<0x88u, 0x90u, 0xb0u, 0xb4u, 0xbcu, 0xdcu, 0xe0u, 0xe8u, 0x108u>);
NFS_BIND_CODE(0x00477900, nfs::dead::WriteThreeMarked<0x8u, 0x10u, 0x2cu, 0x34u, 0x3cu, 0x58u, 0x60u, 0x68u, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x00477900, nfs::dead::WriteThreeMarked<0x8u, 0x10u, 0x2cu, 0x34u, 0x3cu, 0x58u, 0x60u, 0x68u, 0x84u>);

NFS_BIND_CODE(0x0046c150, nfs::dead::SpreadThreeFields<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0046c150, nfs::dead::SpreadThreeFields<0x0u, 0x8u, 0x28u, 0x2cu, 0x34u, 0x54u, 0x58u, 0x60u, 0x80u>);
NFS_BIND_CODE(0x0046c170, nfs::dead::SpreadThreeFields<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0046c170, nfs::dead::SpreadThreeFields<0x4u, 0xcu, 0x28u, 0x30u, 0x38u, 0x54u, 0x5cu, 0x64u, 0x80u>);
NFS_BIND_CODE(0x0046c190, nfs::dead::SpreadThreeFields<0x8u, 0x0u, 0x28u, 0x34u, 0x2cu, 0x54u, 0x60u, 0x58u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x0046c190, nfs::dead::SpreadThreeFields<0x8u, 0x0u, 0x28u, 0x34u, 0x2cu, 0x54u, 0x60u, 0x58u, 0x80u>);
