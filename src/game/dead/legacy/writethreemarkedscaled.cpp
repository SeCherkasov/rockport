#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"
#include "core/original.h"

// WriteThreeMarkedScaled, WriteThreeMarkedScaledFrom, zMisc.obj.

namespace nfs::dead {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace


}  // namespace nfs::dead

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

namespace nfs::dead {
namespace {
// То же самое, но значение уже посчитано на x87 и кладётся оттуда: у
// масштабированной середины целочисленного оригинала нет.
template <unsigned Store, unsigned Compare, unsigned Flag>
inline void WriteMarkedFloat(void* self, float value) {
    const float previous = At<float>(self, Compare);
    At<float>(self, Store) = value;
    if (!(value == previous)) {
        At<unsigned short>(self, Flag) = 2;
    }
}

}  // namespace

template <auto Scale, unsigned S0, unsigned C0, unsigned F0, unsigned S1,
          unsigned C1, unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarkedScaledFrom(void* self, const float* source) {
    WriteMarkedFloat<S0, C0, F0>(self, source[0]);
    WriteMarkedFloat<S1, C1, F1>(
        self, source[1] * *reinterpret_cast<const float*>(Scale.Address()));
    WriteMarkedFloat<S2, C2, F2>(self, source[2]);
}

}  // namespace nfs::dead

namespace nfs::dead {
namespace {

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

// Средняя компонента домножается на константу из .rdata — по адресу 0x00894B48
// лежит 0.93333334f. Что она значит, здесь не видно; адрес и остаётся именем.
template <auto Scale, unsigned S0, unsigned C0, unsigned F0, unsigned S1,
          unsigned C1, unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarkedScaled(void* self, float a, float b,
                                         float c) {
    WriteMarked<S0, C0, F0>(self, a);
    WriteMarkedFloat<S1, C1, F1>(self,
                                 b * *reinterpret_cast<const float*>(Scale.Address()));
    WriteMarked<S2, C2, F2>(self, c);
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x004777e0, nfs::dead::WriteThreeMarkedScaledFrom<NFS_COPY_LOCATION(rdata_00894B48), 0xcu, 0x4u, 0x2cu, 0x38u, 0x30u, 0x58u, 0x64u, 0x5cu, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x004777e0, nfs::dead::WriteThreeMarkedScaledFrom<NFS_COPY_LOCATION(rdata_00894B48), 0xcu, 0x4u, 0x2cu, 0x38u, 0x30u, 0x58u, 0x64u, 0x5cu, 0x84u>);
NFS_BIND_CODE(0x00477720, nfs::dead::WriteThreeMarkedScaledFrom<NFS_COPY_LOCATION(rdata_00894B48), 0x4u, 0xcu, 0x2cu, 0x30u, 0x38u, 0x58u, 0x5cu, 0x64u, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x00477720, nfs::dead::WriteThreeMarkedScaledFrom<NFS_COPY_LOCATION(rdata_00894B48), 0x4u, 0xcu, 0x2cu, 0x30u, 0x38u, 0x58u, 0x5cu, 0x64u, 0x84u>);
NFS_BIND_CODE(0x00477840, nfs::dead::WriteThreeMarkedScaled<NFS_COPY_LOCATION(rdata_00894B48), 0xcu, 0x4u, 0x2cu, 0x38u, 0x30u, 0x58u, 0x64u, 0x5cu, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x00477840, nfs::dead::WriteThreeMarkedScaled<NFS_COPY_LOCATION(rdata_00894B48), 0xcu, 0x4u, 0x2cu, 0x38u, 0x30u, 0x58u, 0x64u, 0x5cu, 0x84u>);
NFS_BIND_CODE(0x00477780, nfs::dead::WriteThreeMarkedScaled<NFS_COPY_LOCATION(rdata_00894B48), 0x4u, 0xcu, 0x2cu, 0x30u, 0x38u, 0x58u, 0x5cu, 0x64u, 0x84u>);
NFS_DIAGNOSTIC_CODE(0x00477780, nfs::dead::WriteThreeMarkedScaled<NFS_COPY_LOCATION(rdata_00894B48), 0x4u, 0xcu, 0x2cu, 0x30u, 0x38u, 0x58u, 0x5cu, 0x64u, 0x84u>);
