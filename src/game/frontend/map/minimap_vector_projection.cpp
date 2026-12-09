#if defined(__i386__)
#include "game/frontend/legacy/minimap.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::frontend {
namespace {
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<Fn*>(At<Pointer>(table, offset));
}
using Vector = const void* NFS_THISCALL(void*);

void ProjectPair(const volatile void* destinationCell, const void* vector) {
    unsigned x;
    // Snapshot all three source words before FLD. The output pointer is read
    // only after FCHS; its two stores may alias either original argument cell.
    asm volatile("movl (%[vector]), %%eax\n\t"
                 "movl 4(%[vector]), %%edx\n\t"
                 "movl 8(%[vector]), %%ecx\n\t"
                 "movl %%eax, %[x]\n\tflds %[x]\n\tfchs\n\t"
                 "movl (%[cell]), %%eax\n\tfstps 4(%%eax)\n\t"
                 "movl %%ecx, (%%eax)"
                 : [x] "=m"(x)
                 : [cell] "r"(destinationCell), [vector] "r"(vector)
                 : "eax", "ecx", "edx", "st", "memory");
}
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::ProjectVehicleVectorsFromIncoming(const volatile void* packet) {
    // Native holds the third argument before either callback or output store.
    void* const vehicle = At<Pointer>(packet, 8);
    const void* const position = Slot<Vector>(vehicle, 0x60)(vehicle);
    ProjectPair(packet, position);
    void* const interfaces = At<Pointer>(vehicle, 4);
    void* const facing = stl::SortedFindValue8(interfaces, CodeAddress(0x004039c0u));
    if (facing == nullptr) return; // The second output pair remains untouched.
    const void* const direction = Slot<Vector>(facing, 0x98)(facing);
    ProjectPair(static_cast<const volatile unsigned char*>(packet) + 4, direction);
}

void __attribute__((naked, noipa))
Minimap::ProjectVehicleVectors(void*, void*, void*) {
    // Keep both actual output-pointer cells available for their late reads.
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Minimap::ProjectVehicleVectorsFromIncoming)
                 : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00579840, nfs::frontend::Minimap::ProjectVehicleVectors);
NFS_DIAGNOSTIC_CODE(0x00579840, nfs::frontend::Minimap::ProjectVehicleVectors);
#else
#include "game/frontend/map/map_numeric.h"
#include <cstring>
#include <bit>
namespace nfs::frontend {
namespace {
void ProjectPair(float* const volatile& destination, const float* vector) {
    unsigned held[3]; std::memcpy(held, vector, 12);
    volatile double loaded = std::bit_cast<float>(held[0]);
    const float negative = static_cast<float>(-loaded);
    float* const output = destination;
    std::memcpy(output + 1, &negative, 4);
    std::memcpy(output, held + 2, 4);
}
}
void MinimapNumeric::ProjectVehicleVectors(float* const volatile& position,
                                           float* const volatile& facing,
                                           MinimapVehicle& vehicle) {
    const float* const point = vehicle.Position();
    ProjectPair(position, point);
    const float* const direction = vehicle.Facing();
    if (direction != nullptr) ProjectPair(facing, direction);
}
}
#endif
