#include "game/render/particles/xbox360_particles.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/render/particles/emitterworldprefix.h"
#include "game/render/particles/emitter_curve_data.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emittersystem.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::math {
long double RandomScaledFrom_45d9e0(float scale, unsigned* state);
}

namespace nfs::render {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}

// 0x0050C160, 245 bytes. Emitter constructor: +8 = 1, +0xC = 0, the list
// head at +0x80 points at itself, +0x7C = the data for `key` from the
// system at 0x009166C0 (0x0050BEF0), +0x10 = 0, the matrix at +0x20 set
// to identity, +0x14 = _ftol of bRandom(2147483648.0, seed 0x008F29E8)
// (0x0045D9E0 answers in st(0)), +0x18 = the record's +0x18 with the low
// half cleared, +0x70 = 0, +0x74 = 1.0, +0x8C = the record, +0x88 = 0,
// half-word +0x1C = 0, +0x78 = 0, half-word +0x1E = the data's
// +0x8->+0x9C half-word plus 2. Answers `self`. Thiscall, `ret 0x8`; the
// EH frame only unwinds.
using Emitter50c160RandomFn = long double(float range, unsigned* seed);

Emitter* Emitter::Initialize(unsigned key, void* record) {
    void* const self = this;
    auto* const emitter = static_cast<volatile ::nfs::render::Emitter*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    emitter->field_8 = 1u;
    emitter->field_c = 0u;
    emitter->field_80 = at + 0x80;
    emitter->field_84 = at + 0x80;
    emitter->field_7c = EmitterSystem::Current().GetOrCreateEmitterData(key);
    emitter->field_10 = 0u;
    emitter->field_14 = 0;
    for (unsigned row = 0; row < 4; ++row) {
        for (unsigned column = 0; column < 4; ++column) {
            emitter->field_20[row * 4 + column] =
                row == column ? 0x3f800000u : 0u;
        }
    }
    const int phase = ::nfs::math::IntegerConversion::ToInt32(
        ::nfs::Named<Emitter50c160RandomFn>(&::nfs::math::RandomScaledFrom_45d9e0)(
            2147483648.0f, reinterpret_cast<unsigned*>(NFS_AT(data_008F2930, 0xb8))));
    // 50C1FE loads data before phase/record writes and the later pointee loads.
    void* const data = emitter->field_7c;
    emitter->field_14 = phase;
    emitter->field_18 = At<volatile unsigned>(record, 0x18) & 0xffff0000u;
    emitter->field_70 = 0u;
    emitter->field_74 = 0x3f800000u;
    emitter->field_8c = record;
    emitter->field_88 = nullptr;
    emitter->field_1c = 0;
    const unsigned short count =
        static_cast<volatile ::nfs::render::EmitterDataRecordPrefix*>(
            xbox360_particles::EmitterAttributeBase(data))->field_9c;
    emitter->field_78 = 0u;
    emitter->field_1e = static_cast<unsigned short>(count + 2);
    return this;
}

}  // namespace nfs::render

namespace nfs::attrib {
void* NFS_THISCALL Construct_50c160(void* self, unsigned key, void* record) {
    return static_cast<::nfs::render::Emitter*>(self)->Initialize(key, record);
}
}

NFS_BIND_CODE(0x0050c160, nfs::attrib::Construct_50c160);
NFS_DIAGNOSTIC_CODE(0x0050c160, nfs::attrib::Construct_50c160);
