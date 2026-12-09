#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// sub / dec / dec against three cases, minus one for anything else
template <unsigned Base, unsigned At0, unsigned At1, unsigned At2>
unsigned NFS_STDCALL ThreeCase(unsigned value) {
    if (value == Base) {
        return At0;
    }
    if (value == Base + 1u) {
        return At1;
    }
    if (value == Base + 2u) {
        return At2;
    }
    return 0xffffffffu;
}

// three words from [ecx+Base] out through the pointer argument
template <unsigned Base>
void* NFS_THISCALL CopyThreeSaved(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, Base);
    At<unsigned>(out, 4) = At<unsigned>(self, Base + 4u);
    At<unsigned>(out, 8) = At<unsigned>(self, Base + 8u);
    return out;
}

// fild of a zero-extended half-word, stored out as a float; al says it worked
template <unsigned Deep, unsigned Off>
unsigned char NFS_THISCALL WordAsFloatOut(void* self, float* out) {
    void* object = At<void*>(self, Deep);
    *out = static_cast<float>(At<unsigned short>(object, Off));
    return 1u;
}

// setne on a whole word: only al carries the answer
template <unsigned Off>
bool NFS_THISCALL FieldIsSet(void* self) {
    return At<unsigned>(self, Off) != 0;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x0049ca30, nfs::shape2::WordAsFloatOut<0xcu, 0x6u>);
NFS_DIAGNOSTIC_CODE(0x0049ca30, nfs::shape2::WordAsFloatOut<0xcu, 0x6u>);
NFS_BIND_CODE(0x0049ce30, nfs::shape2::WordAsFloatOut<0xcu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0049ce30, nfs::shape2::WordAsFloatOut<0xcu, 0x4u>);
NFS_BIND_CODE(0x0049d620, nfs::shape2::WordAsFloatOut<0xcu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0049d620, nfs::shape2::WordAsFloatOut<0xcu, 0x4u>);
NFS_BIND_CODE(0x004a1370, nfs::shape2::WordAsFloatOut<0xcu, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x004a1370, nfs::shape2::WordAsFloatOut<0xcu, 0x8u>);
NFS_BIND_CODE(0x004b4c30, nfs::shape2::ThreeCase<0x0u, 0x4u, 0x2u, 0x3u>);
NFS_DIAGNOSTIC_CODE(0x004b4c30, nfs::shape2::ThreeCase<0x0u, 0x4u, 0x2u, 0x3u>);
NFS_BIND_CODE(0x004da070, nfs::shape2::ThreeCase<0x0u, 0x2u, 0x3u, 0x7u>);
NFS_DIAGNOSTIC_CODE(0x004da070, nfs::shape2::ThreeCase<0x0u, 0x2u, 0x3u, 0x7u>);
NFS_BIND_CODE(0x00700260, nfs::shape2::CopyThreeSaved<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00700260, nfs::shape2::CopyThreeSaved<0x1cu>);
NFS_BIND_CODE(0x00700670, nfs::shape2::FieldIsSet<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00700670, nfs::shape2::FieldIsSet<0xcu>);
NFS_BIND_CODE(0x00707af0, nfs::shape2::CopyThreeSaved<0x68u>);
NFS_DIAGNOSTIC_CODE(0x00707af0, nfs::shape2::CopyThreeSaved<0x68u>);
NFS_BIND_CODE(0x00707b10, nfs::shape2::FieldIsSet<0x38u>);
NFS_DIAGNOSTIC_CODE(0x00707b10, nfs::shape2::FieldIsSet<0x38u>);

}  // namespace
