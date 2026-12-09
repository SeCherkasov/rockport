#include "game/frontend/legacy/minimap.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void* NFS_THISCALL CopyTriple_5db5e0(void*, void*);
}
namespace nfs::frontend {
void PublishTurn_514e20(void*, float);
void NFS_THISCALL PlaceRadarBlip_5675d0(void*, const float*, const float*, void*, char);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}

// The native cdecl packet transports an already published F32 word unchanged.
void __attribute__((naked, noipa)) PublishArtTurnWord(void*, unsigned) {
    asm volatile("jmp %c0" : : "i"(&PublishTurn_514e20) : "memory");
}
}

void Minimap::PublishOpposedTrackArt(unsigned nodeOffset) {
    void* node;
    Word angle;
    asm volatile("flds 172(%2)\n\tmovl (%2,%3), %0\n\tfchs\n\tfstps %1"
                 : "=&r"(node), "=m"(angle)
                 : "r"(this), "r"(nodeOffset) : "st", "memory");
    PublishArtTurnWord(node, angle);
}

void __attribute__((noipa, force_align_arg_pointer)) Minimap::UpdateTrackArt() {
    const unsigned mode = At<Word>(this, 0xc4);
    void* const first = At<Pointer>(this, 0x90);
    if (mode == 0) {
        const unsigned angle = At<Word>(this, 0xac);
        PublishArtTurnWord(first, angle);
        PublishArtTurnWord(At<Pointer>(this, 0x38), 0);
        PublishArtTurnWord(At<Pointer>(this, 0x8c), 0);
    } else {
        PublishArtTurnWord(first, 0);
        PublishOpposedTrackArt(0x38);
        PublishOpposedTrackArt(0x8c);
    }
}

struct Minimap::SourceArt {
    Word words[7];
};

void Minimap::ReadSourceArt(SourceArt& work, void* source) {
    ::nfs::race::CopyTriple_5db5e0(source, &work.words[4]);
}

void* Minimap::ProjectSourceArt(SourceArt& work, void* const volatile& actualTarget) {
    void* target;
    Word across;
    asm volatile("flds %3\n\tmovl %4, %0\n\tfchs\n\tmovl %5, %1\n\tfstps %2"
                 : "=&r"(target), "=&r"(across), "=m"(work.words[3])
                 : "m"(work.words[4]), "m"(actualTarget), "m"(work.words[6])
                 : "st", "memory");
    work.words[2] = across;
    work.words[0] = 0x3f800000u;
    work.words[1] = 0;
    return target;
}

void Minimap::PublishSourceArt(SourceArt& work, void* target) {
    PlaceRadarBlip_5675d0(this, reinterpret_cast<const float*>(&work.words[2]),
                        reinterpret_cast<const float*>(&work.words[0]), target, 0);
    PublishArtTurnWord(target, 0);
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::PlaceSourceElement(void* const volatile& actualTarget, void* source) {
    SourceArt work;
    ReadSourceArt(work, source);
    void* const target = ProjectSourceArt(work, actualTarget);
    PublishSourceArt(work, target);
}

namespace minimap_track_art_entries {
void __attribute__((noipa, force_align_arg_pointer)) UpdateBody(Minimap* self) {
    self->UpdateTrackArt();
}
void __attribute__((noipa, force_align_arg_pointer)) SourceBody(
    Minimap* self, void* const volatile* packet) {
    void* const source = packet[1];
    self->PlaceSourceElement(packet[0], source);
}
void NFS_THISCALL __attribute__((naked, noipa)) Update(Minimap*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&UpdateBody) : "memory");
}
void NFS_THISCALL __attribute__((naked, noipa)) Source(Minimap*, void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&SourceBody) : "eax", "memory");
}
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00567550, nfs::frontend::minimap_track_art_entries::Update);
NFS_DIAGNOSTIC_CODE(0x00567550, nfs::frontend::minimap_track_art_entries::Update);
NFS_BIND_CODE(0x00567830, nfs::frontend::minimap_track_art_entries::Source);
NFS_DIAGNOSTIC_CODE(0x00567830, nfs::frontend::minimap_track_art_entries::Source);
