#if defined(__i386__)
#include "core/hook.h"
#endif
#include "core/original.h"



namespace nfs::math {

// ========================================================== math ====


// 0x004102F0. Componentwise difference of two triples of floats:
// out = this - rhs, and the answer is the `out` pointer itself -- two of the
// callers read [eax+4] straight after the call.
//
// The original computes all three differences onto the x87 stack before it
// stores anything (three fld/fsub pairs, then fxch st(2) and three fstp), so
// it survives being called in place. The three locals below are what keeps
// that property: writing out[0] before reading this[1] would be the
// ChangeBasis mistake again.
//
// float arithmetic is enough here and long double would be wrong: the original
// rounds each difference to single on the `fstp`, and a difference of two
// floats is exact in extended precision, so there is no second rounding to
// reproduce.
float* NFS_THISCALL Subtract3_4102f0(const float* self, float* out,
                                     const float* rhs) {
    const float dx = self[0] - rhs[0];
    const float dy = self[1] - rhs[1];
    const float dz = self[2] - rhs[2];
    out[0] = dx;
    out[1] = dy;
    out[2] = dz;
    return out;
}

// 0x004450C0, and byte for byte the same at 0x00466F20 and 0x00469760: the
// 4x4 identity. Sixteen dwords in ascending order, 0x3F800000 on the diagonal
// and zero everywhere else, and the pointer back as the answer.
//
// The diagonal is written as the raw pattern and not as 1.0f: the original
// moves an immediate, and nothing here goes through the x87 stack.
void* Identity_4450c0(void* matrix) {
    unsigned* const out = static_cast<unsigned*>(matrix);
    for (unsigned index = 0u; index < 16u; ++index) {
        out[index] = (index % 5u == 0u) ? 0x3f800000u : 0u;
    }
    return matrix;
}

}  // namespace nfs::math



#if defined(__i386__)
NFS_BIND_CODE(0x004102f0, nfs::math::Subtract3_4102f0);
NFS_DIAGNOSTIC_CODE(0x004102f0, nfs::math::Subtract3_4102f0);
NFS_BIND_CODE(0x004450c0, nfs::math::Identity_4450c0);
NFS_DIAGNOSTIC_CODE(0x004450c0, nfs::math::Identity_4450c0);
NFS_BIND_CODE(0x00466f20, nfs::math::Identity_4450c0);
NFS_DIAGNOSTIC_CODE(0x00466f20, nfs::math::Identity_4450c0);
NFS_BIND_CODE(0x00469760, nfs::math::Identity_4450c0);
NFS_DIAGNOSTIC_CODE(0x00469760, nfs::math::Identity_4450c0);

#endif
