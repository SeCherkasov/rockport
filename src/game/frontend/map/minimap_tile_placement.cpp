#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/race/session/session_race_settings.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/widgets/feobject.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetField24_515b90(void*, unsigned);
}
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::math {
void NFS_THISCALL StoreFourInBoundedTable(void*, unsigned, float, float, float, float);
}
namespace nfs::world { void* FindByCode_722840(int); }

namespace nfs::frontend {
namespace {
typedef float Float __attribute__((may_alias));
typedef unsigned Word __attribute__((may_alias));
typedef int Integer __attribute__((may_alias));
typedef short Cell __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
long double Wide(float value) { return value; }
// Native AH&05 parity: only an ordered, strictly lower value selects the low half.
bool BelowHalf(long double value) {
    unsigned short status;
    const float half = Constant(NFS_AT(sharedGeneralHalf));
    asm volatile("fldt %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(value), "m"(half) : "st");
    return ((status >> 8) & 5u) == 1u;
}
void WriteVector(void* object, unsigned kind, const float* pair) {
    static_cast<FEObject*>(object)->WriteVector2(kind, pair, 0);
    At<Word>(object, 0x1c) |= 0x400000u;
}
}

// The original reuses its position output as cells/rest, and heading output as
// scale/row. Providers may retain those addresses: these are shared scratch
// cells, not independent C++ values. No initial contents are invented.
struct Minimap::TilePlacement {
    alignas(4) unsigned char bytes[0xac];
    volatile Float& F(unsigned offset) { return At<Float>(bytes, offset); }
    volatile Word& W(unsigned offset) { return At<Word>(bytes, offset); }
    volatile Integer& I(unsigned offset) { return At<Integer>(bytes, offset); }
    volatile Cell& C(unsigned index) { return At<Cell>(bytes, 4 + index * 2); }
    float* Pair(unsigned offset) { return reinterpret_cast<float*>(bytes + offset); }
    char* Text() { return reinterpret_cast<char*>(bytes + 0x2c); }
};

void Minimap::ChooseTileCells(TilePlacement& work) {
    void* const track = At<void*>(this, 0x98);
    const long double scale = Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) /
                              At<Float>(track, 0xb4);
    const long double across = (Wide(work.F(4)) - At<Float>(track, 0xac)) * scale;
    const long double down = (Wide(At<Float>(track, 0xb0)) - work.F(8)) * scale;
    work.F(0x28) = down + Constant(NFS_AT(sharedUnitAndBaseInterface));
    const long double column = across * Constant(NFS_AT(earlySharedFloatEight));
    work.F(0x28) = Wide(work.F(0x28)) * Constant(NFS_AT(earlySharedFloatEight));
    const int cellX = math::IntegerConversion::ToInt32(column);
    work.I(4) = cellX;
    const long double fractionX = column - work.I(4);
    const int cellY = math::IntegerConversion::ToInt32(work.F(0x28));
    work.I(4) = cellY;
    const long double fractionY = Wide(work.F(0x28)) - work.I(4);
    work.F(0) = fractionY;
    const bool left = BelowHalf(fractionX);
    const bool top = BelowHalf(fractionY);
    work.F(0x20) = left ? fractionX : fractionX - Constant(NFS_AT(sharedUnitAndBaseInterface));
    if (!top) work.F(0) = Wide(work.F(0)) - Constant(NFS_AT(sharedUnitAndBaseInterface));
    const unsigned cell = static_cast<unsigned>(cellX) + static_cast<unsigned>(cellY) * 8u;
    const unsigned first = cell - (left ? 1u : 0u) - (top ? 8u : 0u);
    work.C(0) = static_cast<short>(first);
    work.C(1) = static_cast<short>(first + 1u);
    work.C(2) = static_cast<short>(first + 8u);
    work.C(3) = static_cast<short>(first + 9u);
}

void Minimap::BindTileTextures(TilePlacement& work) {
    ChoppedMinimapCache::Shared()->Reconcile(
        reinterpret_cast<const short*>(work.bytes + 4), 4);
    for (unsigned i = 0; i != 4; ++i) {
        const int cell = work.C(i);
        ChoppedMinimapCache* const cache = ChoppedMinimapCache::Shared();
        const char* const stem = reinterpret_cast<const char*>(cache) + 8;
        const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_008A04B8));
        cache->FormatTextureName(work.Text(), 0x80, cell);
        // 579AC4 leaves Format's five words beneath HashFormatted's text word.
        // They remain actual variadic words even when the generated text has %.
        const unsigned hash = str::HashFormatted(work.Text(), work.Text(), 0x80, format, stem, cell);
        SetField24_515b90(At<void*>(this, 0x3c + i * 4), hash);
    }
}

void Minimap::WriteTileVectors(TilePlacement& work) {
    work.F(0x20) = Wide(work.F(0x20)) * At<Float>(this, 0xa8);
    void* const first = At<void*>(this, 0x3c);
    work.F(0) = Wide(work.F(0)) * At<Float>(this, 0xa8);
    work.W(0x18) = 0x3f800000u;
    work.W(0x1c) = 0x3f800000u;
    const long double size = Wide(At<Float>(this, 0xa8)) - Constant(NFS_AT(sharedUnitAndBaseInterface));
    work.F(0x10) = size;
    work.F(0x24) = size;
    work.F(0x14) = size;
    WriteVector(first, 5, work.Pair(0x10));
    void* const firstAgain = At<void*>(this, 0x3c);
    static_cast<FEObject*>(firstAgain)->WriteVector2(6, work.Pair(0x18), 0);
    const unsigned firstFlags = At<Word>(firstAgain, 0x1c);
    const long double rest = Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - work.F(0x24);
    const unsigned sizeBits = work.W(0x24);
    At<Word>(firstAgain, 0x1c) = firstFlags | 0x400000u;
    work.F(4) = rest;
    work.F(0x18) = rest;
    work.W(0x14) = sizeBits;
    work.W(0x10) = 0;
    work.W(0x1c) = 0x3f800000u;
    WriteVector(At<void*>(this, 0x40), 5, work.Pair(0x10));
    void* const second = At<void*>(this, 0x40);
    static_cast<FEObject*>(second)->WriteVector2(6, work.Pair(0x18), 0);
    const long double secondRest = work.F(4);
    const unsigned secondFlags = At<Word>(second, 0x1c);
    const unsigned secondSize = work.W(0x24);
    At<Word>(second, 0x1c) = secondFlags | 0x400000u;
    work.F(0x1c) = secondRest;
    work.W(0x10) = secondSize;
    work.W(0x14) = 0;
    work.W(0x18) = 0x3f800000u;
    WriteVector(At<void*>(this, 0x44), 5, work.Pair(0x10));
    void* const third = At<void*>(this, 0x44);
    static_cast<FEObject*>(third)->WriteVector2(6, work.Pair(0x18), 0);
    const long double thirdRest = work.F(4);
    At<Word>(third, 0x1c) |= 0x400000u;
    work.F(0x1c) = thirdRest;
    work.F(0x18) = work.F(4);
    work.W(0x10) = 0;
    work.W(0x14) = 0;
    WriteVector(At<void*>(this, 0x48), 5, work.Pair(0x10));
}

void Minimap::WriteTileCorners(TilePlacement& work) {
    void* const fourth = At<void*>(this, 0x48);
    static_cast<FEObject*>(fourth)->WriteVector2(6, work.Pair(0x18), 0);
    const long double x = -Wide(work.F(0x20));
    const unsigned fourthFlags = At<Word>(fourth, 0x1c);
    const long double y = -Wide(work.F(0));
    At<Word>(fourth, 0x1c) = fourthFlags | 0x400000u;
    work.F(4) = y;
    work.F(0x14) = y;
    work.F(0x1c) = y;
    work.F(0x10) = x;
    work.F(0x18) = x;
    for (unsigned i = 0; i != 4; ++i) {
        const unsigned base = 0x4c + i * 0x10;
        math::StoreFourInBoundedTable(At<void*>(this, 0x3c + i * 4), 0,
            Wide(work.F(0x10)) + At<Float>(this, base),
            Wide(work.F(0x14)) + At<Float>(this, base + 4),
            Wide(work.F(0x18)) + At<Float>(this, base + 8),
            Wide(work.F(0x1c)) + At<Float>(this, base + 12));
    }
}

void Minimap::PositionTileArt(TilePlacement& work) {
    // Keep X wide across both publications, Y rounded before either. Loads of
    // the map origins precede the depth store; arrow storage is fetched afresh
    // after the map stores. This short window preserves their possible aliases.
    const float factor = Constant(NFS_AT(rdata_008A0D64));
    asm volatile(
        "flds 32(%[scratch])\n\tfmuls %[factor]\n\t"
        "movl 164(%[self]), %%edx\n\t"
        "flds 0(%[scratch])\n\tfmuls %[factor]\n\t"
        "movl 56(%[self]), %%eax\n\tmovl %%edx, 12(%[scratch])\n\t"
        "movl 44(%%eax), %%eax\n\tfstps 0(%[scratch])\n\taddl $28, %%eax\n\t"
        "flds 156(%[self])\n\tfsub %%st(1), %%st\n\tflds 160(%[self])\n\t"
        "movl 12(%[scratch]), %%edx\n\tmovl %%edx, 8(%%eax)\n\t"
        "fsubs 0(%[scratch])\n\tfxch %%st(1)\n\tfstps 0(%%eax)\n\tfstps 4(%%eax)\n\t"
        "movl 56(%[self]), %%eax\n\tmovl 44(%%eax), %%eax\n\t"
        "fadds %[arrowX]\n\taddl $16, %%eax\n\tflds %[arrowY]\n\t"
        "fadds 0(%[scratch])\n\tfxch %%st(1)\n\tmovl $0, 8(%%eax)\n\t"
        "fstps 0(%%eax)\n\tfstps 4(%%eax)"
        : : [self] "r"(this), [scratch] "r"(work.bytes), [factor] "m"(factor),
            [arrowX] "m"(MinimapArrowOffsetX()), [arrowY] "m"(MinimapArrowOffsetY())
        : "eax", "edx", "memory", "st", "st(1)");
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::PlaceTilesForPlayer(void* const volatile& player) {
    TilePlacement work;
    asm volatile("" : "=m"(work));
    void* const track = world::FindByCode_722840(static_cast<int>(race::SessionRaceSettings::Current().trackCode));
    // Native 579917 reads S4 after the callback but BEFORE publishing +98.
    void* const currentPlayer = player;
    At<void*>(this, 0x98) = track;
    using Vehicle = void* NFS_THISCALL(void*);
    auto* const table = At<void*>(currentPlayer, 0);
    void* const vehicle = At<Vehicle*>(table, 4)(currentPlayer);
    ::nfs::frontend::Minimap::ProjectVehicleVectors(work.Pair(4), work.Pair(0x24), vehicle);
    ChooseTileCells(work);
    BindTileTextures(work);
    WriteTileVectors(work);
    WriteTileCorners(work);
    PositionTileArt(work);
}

namespace minimap_tile_entries {
void __attribute__((noipa, force_align_arg_pointer)) Body(Minimap* self, void* const volatile* player) {
    self->PlaceTilesForPlayer(*player);
}
void NFS_THISCALL __attribute__((naked, noipa)) Place(Minimap*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $4" : : "i"(&Body) : "memory");
}
}
}
NFS_BIND_CODE(0x00579900, nfs::frontend::minimap_tile_entries::Place);
NFS_DIAGNOSTIC_CODE(0x00579900, nfs::frontend::minimap_tile_entries::Place);
#else
#include "game/frontend/map/map_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
namespace nfs::frontend {
void MinimapNumeric::PlaceTiles(MinimapPlayer* const volatile& player) {
    MapTrack* const selected = services.FindTrack();
    MinimapPlayer* const heldPlayer = player;
    track = selected;
    MinimapVehicle* const vehicle = heldPlayer->Vehicle();
    float position[2], headingPair[2];
    float* positionCell = position; float* headingCell = headingPair;
    ProjectVehicleVectors(positionCell, headingCell, *vehicle);
    math::WithPrecision([&]<class Real>() {
        const Real reciprocal = Real(1) / track->span;
        const Real across = (Real(position[0]) - track->originX) * reciprocal;
        const Real down = (Real(track->originY) - position[1]) * reciprocal;
        float row = math::StoreCalculation32(down + Real(1));
        const Real column = across * Real(8);
        row = math::StoreCalculation32(Real(row) * Real(8));
        const int cellX = math::IntegerConversion::ToInt32(column);
        const math::Calculation fractionX = math::RoundCalculation<Real>(math::Calculation(column) - cellX);
        const int cellY = math::IntegerConversion::ToInt32(row);
        const math::Calculation fractionY = math::RoundCalculation<Real>(math::Calculation(row) - cellY);
        float dy = math::StoreCalculation32(fractionY);
        const bool left = fractionX < 0.5, top = fractionY < 0.5;
        float dx = math::StoreCalculation32(left ? fractionX : math::RoundCalculation<Real>(fractionX - 1));
        if (!top) dy = math::StoreCalculation32(Real(dy) - Real(1));
        const unsigned cell = static_cast<unsigned>(cellX) + static_cast<unsigned>(cellY) * 8u;
        const unsigned first = cell - (left ? 1u : 0u) - (top ? 8u : 0u);
        short cells[]{static_cast<short>(first), static_cast<short>(first + 1),
                      static_cast<short>(first + 8), static_cast<short>(first + 9)};
        services.ReconcileTiles(cells, 4);
        char text[128];
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned hash = services.TileTexture(cells[i], text, sizeof text);
            tiles[i]->textureHash = hash;
        }
        dx = math::StoreCalculation32(Real(dx) * zoom);
        MapArt* const firstTile = tiles[0];
        dy = math::StoreCalculation32(Real(dy) * zoom);
        float pair[2], opposite[2]{1, 1};
        const Real wideSize = Real(zoom) - Real(1);
        pair[0] = math::StoreCalculation32(wideSize);
        const float size = math::StoreCalculation32(wideSize);
        pair[1] = math::StoreCalculation32(wideSize);
        firstTile->Vector(5, pair); firstTile->flags |= 0x400000u;
        MapArt* output = tiles[0]; output->Vector(6, opposite);
        const Real rest = Real(1) - size;
        output->flags |= 0x400000u;
        const float heldRest = math::StoreCalculation32(rest);
        opposite[0] = math::StoreCalculation32(rest); pair[1] = size; pair[0] = 0; opposite[1] = 1;
        output = tiles[1]; output->Vector(5, pair); output->flags |= 0x400000u;
        output = tiles[1]; output->Vector(6, opposite); output->flags |= 0x400000u;
        opposite[1] = heldRest; pair[0] = size; pair[1] = 0; opposite[0] = 1;
        output = tiles[2]; output->Vector(5, pair); output->flags |= 0x400000u;
        output = tiles[2]; output->Vector(6, opposite); output->flags |= 0x400000u;
        opposite[1] = heldRest; opposite[0] = heldRest; pair[0] = 0; pair[1] = 0;
        output = tiles[3]; output->Vector(5, pair); output->flags |= 0x400000u;
        output = tiles[3]; output->Vector(6, opposite);
        const Real x = -Real(dx), y = -Real(dy); output->flags |= 0x400000u;
        float offsets[4]{math::StoreCalculation32(x), math::StoreCalculation32(y),
                         math::StoreCalculation32(x), math::StoreCalculation32(y)};
        for (unsigned i = 0; i < 4; ++i) {
            float values[4];
            for (unsigned n = 0; n < 4; ++n)
                values[n] = math::StoreCalculation32(Real(offsets[n]) + tileCorners[i][n]);
            std::memcpy(tiles[i]->corners, values, sizeof values);
        }
        const Real shiftX = Real(dx) * Real(128);
        const unsigned depth = depthWord;
        const float shiftY = math::StoreCalculation32(Real(dy) * Real(128));
        MapArt* const map = art;
        const Real mapX = Real(originX) - shiftX;
        const Real mapYOrigin = originY;
        std::memcpy(map->position + 2, &depth, 4);
        const Real mapY = mapYOrigin - shiftY;
        map->position[0] = math::StoreCalculation32(mapX);
        map->position[1] = math::StoreCalculation32(mapY);
        MapArt* const arrow = art;
        const Real arrowX = shiftX + environment.arrowX;
        const Real arrowY = Real(environment.arrowY) + shiftY;
        arrow->arrow[2] = 0;
        arrow->arrow[0] = math::StoreCalculation32(arrowX);
        arrow->arrow[1] = math::StoreCalculation32(arrowY);
    });
}
}
#endif
