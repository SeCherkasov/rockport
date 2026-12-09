#include "core/hook.h"
#include "game/audio/original_data/objects.h"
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

// sub / dec against two cases, minus one for anything else
template <unsigned Base, unsigned At0, unsigned At1>
unsigned NFS_STDCALL TwoCase(unsigned value) {
    if (value == Base) {
        return At0;
    }
    if (value == Base + 1u) {
        return At1;
    }
    return 0xffffffffu;
}

// the head and six words to zero
template <unsigned Head, unsigned O1, unsigned O2, unsigned O3, unsigned O4,
          unsigned O5, unsigned O6>
void* NFS_THISCALL InitHeadSix(void* self) {
    At<unsigned>(self, 0) = []() -> unsigned {
        {
            static_assert(Head == 0x00898b94u);
            return NFS_AT(rdata_00898B50, 0x44);
        }
    }();
    At<unsigned>(self, O1) = 0u;
    At<unsigned>(self, O2) = 0u;
    At<unsigned>(self, O3) = 0u;
    At<unsigned>(self, O4) = 0u;
    At<unsigned>(self, O5) = 0u;
    At<unsigned>(self, O6) = 0u;
    return self;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x004daa60, nfs::shape2::ThreeCase<0x0u, 0x1u, 0xbu, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x004daa60, nfs::shape2::ThreeCase<0x0u, 0x1u, 0xbu, 0xcu>);
NFS_BIND_CODE(0x004dcb50, nfs::shape2::TwoCase<0x0u, 0x7u, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x004dcb50, nfs::shape2::TwoCase<0x0u, 0x7u, 0x2u>);
NFS_BIND_CODE(0x004e1230, nfs::shape2::InitHeadSix<0x898b94u, 0x4u, 0x8u, 0xcu, 0x10u, 0x14u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x004e1230, nfs::shape2::InitHeadSix<0x898b94u, 0x4u, 0x8u, 0xcu, 0x10u, 0x14u, 0x18u>);

}  // namespace
