#include "core/hook.h"
#include "core/original.h"

// ClampIntoField, EA library unit 03.

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
// Значение, зажатое между двумя полями объекта; прежнее сохраняется рядом.
//
// Обе границы берутся включительно с одной стороны: при равенстве нижней
// остаётся нижняя, при равенстве верхней берётся верхняя. NaN оригинал
// отправляет в верхнюю границу — обе проверки при несравнимости идут по той же
// ветке, что и «больше», — и порядок сравнений ниже это сохраняет.
template <unsigned Low, unsigned High, unsigned Value, unsigned Previous>
void NFS_THISCALL ClampIntoField(void* self, float value) {
    At<unsigned>(self, Previous) = At<unsigned>(self, Value);

    const float low = At<float>(self, Low);
    float result = value > low ? value : low;

    const float high = At<float>(self, High);
    if (result < high) {
        At<float>(self, Value) = result;
    } else {
        At<unsigned>(self, Value) = At<unsigned>(self, High);
    }
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa2e0,
            nfs::frontend::ClampIntoField<0x14u, 0x18u, 0x20u, 0x24u>);
NFS_DIAGNOSTIC_CODE(0x007aa2e0,
            nfs::frontend::ClampIntoField<0x14u, 0x18u, 0x20u, 0x24u>);
