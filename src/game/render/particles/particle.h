#pragma once

#include <cstddef>
#include "game/render/particles/particlekind.h"
#include "core/field.h"
#include "core/original.h"

namespace nfs::render {

// 0x00509710 initializes these exact DWORD/WORD/BYTE fields. Spawn
// 0x00509B30 and Update 0x00508C30 use the float slots; 0x004FEF50 reads
// size and unsigned spin. Opaque gaps carry no inferred element bound.
struct ParticlePrefix {
    // Selects one animated cell in two packed UV corners (native cdecl4).
    static unsigned __attribute__((naked, noipa)) SelectUvCell(
        int columns, int cell, unsigned* first, unsigned* last);

    void* next;
    void* previous;
    unsigned colour;
    float size;
    float field_10;
    float field_14;
    float field_18;
    unsigned char unk_1C[20];
    float field_30;
    float field_34;
    float field_38;
    unsigned char unk_3C[20];
    float field_50;
    float field_54;
    float field_58;
    unsigned flags;
    unsigned uv_first;
    unsigned uv_last;
    unsigned short life;
    unsigned short spin;
    unsigned short uv_frame;
    unsigned char field_6e;
    unsigned char field_6f;

private:
    static unsigned SelectUvCellHeld(void* nativeFrame, int columns,
        unsigned* first, unsigned* last, const long double* firstHigh,
        const long double* firstLow);
};
static_assert(sizeof(void*) == 4);
static_assert(sizeof(ParticlePrefix) == 0x70);
static_assert(offsetof(ParticlePrefix, next) == 0x0);
static_assert(offsetof(ParticlePrefix, previous) == 0x4);
static_assert(offsetof(ParticlePrefix, colour) == 0x8);
static_assert(offsetof(ParticlePrefix, size) == 0xC);
static_assert(offsetof(ParticlePrefix, field_10) == 0x10);
static_assert(offsetof(ParticlePrefix, field_14) == 0x14);
static_assert(offsetof(ParticlePrefix, field_18) == 0x18);
static_assert(offsetof(ParticlePrefix, field_30) == 0x30);
static_assert(offsetof(ParticlePrefix, field_34) == 0x34);
static_assert(offsetof(ParticlePrefix, field_38) == 0x38);
static_assert(offsetof(ParticlePrefix, field_50) == 0x50);
static_assert(offsetof(ParticlePrefix, field_54) == 0x54);
static_assert(offsetof(ParticlePrefix, field_58) == 0x58);
static_assert(offsetof(ParticlePrefix, flags) == 0x5C);
static_assert(offsetof(ParticlePrefix, uv_first) == 0x60);
static_assert(offsetof(ParticlePrefix, uv_last) == 0x64);
static_assert(offsetof(ParticlePrefix, life) == 0x68);
static_assert(offsetof(ParticlePrefix, spin) == 0x6A);
static_assert(offsetof(ParticlePrefix, uv_frame) == 0x6C);
static_assert(offsetof(ParticlePrefix, field_6e) == 0x6E);
static_assert(offsetof(ParticlePrefix, field_6f) == 0x6F);

// The original indexes with an unchecked unsigned WORD kind. Reject indices
// outside our 66 counters; callers still unlink and free invalid particles.
inline unsigned ParticleReadWord(const void* base, unsigned offset) {
    unsigned value;
    const auto address = reinterpret_cast<::nfs::Address>(base) + offset;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address), 4);
    return value;
}
inline unsigned* ParticleKindCounter(void* system, unsigned kind) {
    if (!IsParticleKindValid(kind)) return nullptr;
    return reinterpret_cast<unsigned*>(reinterpret_cast<::nfs::Address>(system) +
                                       kind * 4u + 4u);
}
}  // namespace nfs::render
