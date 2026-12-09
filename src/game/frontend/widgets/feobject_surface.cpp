#include "game/frontend/widgets/feobject.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef short SignedPixel __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

template<class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(object) + offset);
}

// Native first loads the signed pixel count with FILD, then consumes a
// memory F32 operand. Division returns ST0 without an intermediate F32 store.
long double DivideSpan(int pixels, const volatile float& span) {
    long double result;
    asm volatile("fildl %1; fdivrs %2"
                 : "=t"(result) : "m"(pixels), "m"(span) : "memory");
    return result;
}

void MultiplyInto(int pixels, const volatile float& factor,
                  volatile float& output) {
    asm volatile("fildl %1; fmuls %2; fstps %0"
                 : "=m"(output) : "m"(pixels), "m"(factor)
                 : "st", "memory");
}

void DivideInto(int pixels, const volatile float& value,
                volatile float& output) {
    asm volatile("fildl %1; fdivrs %2; fstps %0"
                 : "=m"(output) : "m"(pixels), "m"(value)
                 : "st", "memory");
}
}

long double FEObject::SurfaceRatioFromCells(volatile unsigned* incoming,
                                           unsigned axis) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    const unsigned kind = Field<Word>(object, 0x18);
    void* const geometry = Field<Pointer>(object, 0x2c);
    const unsigned span = 0x38u + axis * 4u;
    switch (kind) {
        case 1u:
        case 7u:
        case 9u:
        case 12u: {
            void* const surface = render::GetTextureInfo_503400(
                Field<Word>(object, 0x24), 1, 0);
            const int pixels = Field<SignedPixel>(surface, 0x44u + axis * 2u);
            incoming[0] = static_cast<unsigned>(pixels);
            return DivideSpan(pixels, Field<float>(geometry, span));
        }
        case 2u:
            return Field<float>(geometry, span);
        default:
            return *reinterpret_cast<const volatile float*>(
                NFS_AT(sharedUnitAndBaseInterface));
    }
}

unsigned FEObject::ReadSurfacePairFromCells(
    volatile unsigned* incoming, unsigned factor, unsigned initialReply) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    if (object == nullptr) return initialReply;
    void* const surface = render::GetTextureInfo_503400(
        Field<Word>(object, 0x24), 1, 0);

    const int across = Field<SignedPixel>(surface, 0x44);
    void* const firstGeometry = Field<Pointer>(object, 0x2c);
    incoming[0] = static_cast<unsigned>(across);
    auto* const acrossOutput = reinterpret_cast<volatile float*>(incoming[1]);
    MultiplyInto(across, Field<float>(firstGeometry, factor), *acrossOutput);

    const int down = Field<SignedPixel>(surface, 0x46);
    void* const secondGeometry = Field<Pointer>(object, 0x2c);
    auto* const downOutput = reinterpret_cast<volatile float*>(incoming[2]);
    incoming[0] = static_cast<unsigned>(down);
    MultiplyInto(down, Field<float>(secondGeometry, factor + 4u), *downOutput);
    return reinterpret_cast<unsigned>(secondGeometry);
}

unsigned FEObject::WriteSurfacePairFromCells(
    volatile unsigned* incoming, unsigned factor, unsigned initialReply) {
    auto* const object = reinterpret_cast<FEObject*>(incoming[0]);
    if (object == nullptr) return initialReply;
    void* const surface = render::GetTextureInfo_503400(
        Field<Word>(object, 0x24), 1, 0);

    const int across = Field<SignedPixel>(surface, 0x44);
    incoming[0] = static_cast<unsigned>(across);
    void* const firstGeometry = Field<Pointer>(object, 0x2c);
    DivideInto(across, reinterpret_cast<volatile float*>(incoming)[1],
               Field<float>(firstGeometry, factor));

    const int down = Field<SignedPixel>(surface, 0x46);
    incoming[0] = static_cast<unsigned>(down);
    void* const secondGeometry = Field<Pointer>(object, 0x2c);
    DivideInto(down, reinterpret_cast<volatile float*>(incoming)[2],
               Field<float>(secondGeometry, factor + 4u));
    Field<Word>(object, 0x1c) |= 0x400000u;
    return static_cast<unsigned>(down);
}

// Original cdecl cells begin at S+4. Ratio fronts borrow that cell; pair
// fronts also capture the incoming EAX for the native null-object return.
#define SURFACE_RATIO_FRONT(Name, Axis) \
long double FEObject::Name(FEObject*) { \
    asm volatile("leal 4(%%esp), %%eax; pushl %0; " \
                 ".cfi_adjust_cfa_offset 4; pushl %%eax; " \
                 ".cfi_adjust_cfa_offset 4; call %P1; addl $8, %%esp; " \
                 ".cfi_adjust_cfa_offset -8; ret" \
                 : : "i"(Axis), "i"(&FEObject::SurfaceRatioFromCells) \
                 : "memory"); \
}

#define SURFACE_PAIR_FRONT(Name, Body, Factor, A, B) \
unsigned FEObject::Name(FEObject*, A, B) { \
    asm volatile("pushl %%eax; .cfi_adjust_cfa_offset 4; " \
                 "leal 8(%%esp), %%eax; pushl %0; " \
                 ".cfi_adjust_cfa_offset 4; pushl %%eax; " \
                 ".cfi_adjust_cfa_offset 4; call %P1; addl $12, %%esp; " \
                 ".cfi_adjust_cfa_offset -12; ret" \
                 : : "i"(Factor), "i"(&FEObject::Body) : "memory"); \
}

SURFACE_RATIO_FRONT(SurfaceWidthRatio, 0u)
SURFACE_RATIO_FRONT(SurfaceHeightRatio, 1u)
SURFACE_PAIR_FRONT(ReadSurfaceExtent, ReadSurfacePairFromCells, 0x44u,
                   float*, float*)
SURFACE_PAIR_FRONT(ReadSurfaceScale, ReadSurfacePairFromCells, 0x4cu,
                   float*, float*)
SURFACE_PAIR_FRONT(WriteSurfaceExtent, WriteSurfacePairFromCells, 0x44u,
                   unsigned, unsigned)
SURFACE_PAIR_FRONT(WriteSurfaceScale, WriteSurfacePairFromCells, 0x4cu,
                   unsigned, unsigned)

#undef SURFACE_RATIO_FRONT
#undef SURFACE_PAIR_FRONT
}

NFS_BIND_CODE(0x005152a0, nfs::frontend::FEObject::SurfaceWidthRatio);
NFS_DIAGNOSTIC_CODE(0x005152a0, nfs::frontend::FEObject::SurfaceWidthRatio);
NFS_BIND_CODE(0x00515310, nfs::frontend::FEObject::SurfaceHeightRatio);
NFS_DIAGNOSTIC_CODE(0x00515310, nfs::frontend::FEObject::SurfaceHeightRatio);
NFS_BIND_CODE(0x00515640, nfs::frontend::FEObject::ReadSurfaceExtent);
NFS_DIAGNOSTIC_CODE(0x00515640, nfs::frontend::FEObject::ReadSurfaceExtent);
NFS_BIND_CODE(0x00515690, nfs::frontend::FEObject::ReadSurfaceScale);
NFS_DIAGNOSTIC_CODE(0x00515690, nfs::frontend::FEObject::ReadSurfaceScale);
NFS_BIND_CODE(0x005156e0, nfs::frontend::FEObject::WriteSurfaceExtent);
NFS_DIAGNOSTIC_CODE(0x005156e0, nfs::frontend::FEObject::WriteSurfaceExtent);
NFS_BIND_CODE(0x00515730, nfs::frontend::FEObject::WriteSurfaceScale);
NFS_DIAGNOSTIC_CODE(0x00515730, nfs::frontend::FEObject::WriteSurfaceScale);
