#if defined(__i386__)
#include "game/array/element_lifetime.h"
#include "game/render/scene/frame_matrices.h"
#include "game/runtime/exit_registry.h"
#include "game/render/lighting/light_flare_renderer.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

namespace detail {
constinit PooledFlareControl pooledFlareControl{};
}

// Only the stride and the two fields used by native 0x507770 are named.
struct __attribute__((may_alias)) PooledFlareRenderer::Record {
    unsigned char unknown00[0x10];
    unsigned volatile gateIndexBits;
    unsigned char unknown14[0x18];
    unsigned char volatile kind;
    unsigned char unknown2d[3];
};

namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address), 0);
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

// Native loads the selected float through x87 before storing the amount.
float CopyNumericFloat(unsigned bits) {
    float result;
    asm volatile("flds %1\n\tfstps %0"
        : "=m"(result) : "m"(bits) : "st", "memory");
    return result;
}

}  // namespace

char* PooledFlareRenderer::RecordStorage(unsigned index) {
    static_assert(sizeof(Record) == 0x30);
    struct alignas(16) Storage {
        unsigned char alignmentPrefix[8];
        Record records[SlotCapacity];
    };
    static_assert(offsetof(Storage, records) == 8);
    static constinit Storage storage{};
    const unsigned base = reinterpret_cast<unsigned>(&storage.records[0]);
    return reinterpret_cast<char*>(base + index * sizeof(Record));
}

void* PooledFlareRenderer::TakeSlot(unsigned viewMask) {
    const unsigned taken = Control().count;
    if (taken == SlotCapacity) return nullptr;
    SetViewMask(taken, viewMask);
    void* const record = RecordStorage(taken);
    Control().count = taken + 1u;
    return record;
}

void PooledFlareRenderer::InitializeRecords() {
    static constinit unsigned initialized{};
    if (initialized != 0u) return;
    initialized = 1u;

    // Native 0x004FC7B0 stops 0x960 bytes after the base: all 50 records.
    static_assert(sizeof(Record) == 0x30);
    auto* record = RecordStorage();
    for (unsigned index = 0; index < SlotCapacity; ++index, record += sizeof(Record)) {
        record[0x2d] = 0;
        *reinterpret_cast<unsigned*>(record + 0x20) = 0;
        *reinterpret_cast<unsigned*>(record + 0x24) = 0;
        *reinterpret_cast<unsigned*>(record + 0x28) = 0xbf800000u;
        *reinterpret_cast<unsigned*>(record + 0x1c) = 0x4479c000u;
    }
}

void PooledFlareRenderer::Render(SceneView& view) {
    static_assert(sizeof(Record) == 0x30);
    static_assert(__builtin_offsetof(Record, gateIndexBits) == 0x10);
    static_assert(__builtin_offsetof(Record, kind) == 0x2c);

    // The mask is held across callbacks; the draw mode is read again later.
    const unsigned mask = 1u << (static_cast<unsigned>(view.index) & 31u);
    const volatile PooledFlareControl& control = Control();
    if (__builtin_bit_cast(int, control.count) <= 0) return;

    unsigned cursor = reinterpret_cast<unsigned>(RecordStorage());
    unsigned index = 0;
    for (;;) {
        auto& record = *reinterpret_cast<Record*>(cursor);
        const unsigned char kind = record.kind;
        if (PassesGate(record, kind)) {
            const float amount = ResolveAmount(kind);
            if ((static_cast<const volatile unsigned&>(ViewMaskAt(index)) & mask) == 0) {
                Draw(view, record, amount);
            }
        }

        // Amount and draw callbacks may change the number of records.
        const int count = __builtin_bit_cast(int, control.count);
        ++index;
        cursor += 0x30;
        if (__builtin_bit_cast(int, index) >= count) return;
    }
}

bool PooledFlareRenderer::PassesGate(Record& record, unsigned char kind) {
    const volatile PooledFlareControl& control = Control();
    if (kind == 0x12 && control.gates[0] == 0) return false;

    // Native 0x5077bc loads this word and calls _ftol (0x7c4b80), even for
    // kinds which do not use the resulting gate-table index.
    const int turn = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(
        record.gateIndexBits);
    int gate = turn % 3;
    if (gate < 0) gate = -gate;
    if (kind == 0x11 && control.gates[gate] == 0) return false;
    if (kind == 0x13 && control.gates[2] == 0) return false;
    return true;
}

float PooledFlareRenderer::ResolveAmount(unsigned char kind) {
    if (kind != 0x15) return 1.0f;

    void* const source = Global<void*>(NFS_AT(bss_00919650, 0x68));
    float held = 1.0f;
    if (source != nullptr) {
        const long double one = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
        const long double level = Field<float>(source, 0x290);
        held = Narrow(one - level);
    }

    // The first float store precedes this callback. The selected amount has
    // its own float store after the callback, as at native 0x50783d.
    const int hidden = ::nfs::CodeAt<int(void*, int)>(0x0073cfe0u)(
        reinterpret_cast<void*>(NFS_AT(bss_00919650)), 1);
    const unsigned bits = hidden != 0
        ? Global<unsigned>(NFS_AT(sharedFloatZero))
        : __builtin_bit_cast(unsigned, held);
    return CopyNumericFloat(bits);
}

void PooledFlareRenderer::Draw(SceneView& view, Record& record, float amount) {
    const int mode = view.index;
    void* const localWorld = DefaultWorldTransform();
    if (mode == 3 || (mode >= 0x12 && mode <= 0x17)) {
        LightFlareRenderer::Render(view, &record, localWorld, amount, 0, 1, 0.0f, 0, 1.0f);
    } else if (mode == 4) {
        LightFlareRenderer::Render(view, &record, localWorld, amount, 2, 2, 0.0f, 0, 1.0f);
    } else {
        LightFlareRenderer::Render(view, &record, localWorld,
            1.0f, 0, mode == 1 ? 3 : 4, 0.0f, 0, 1.0f);
    }
}

// Native 0x507770 captures its sole caller pointer once and has a bare RET.
void eRenderLightFlarePool(void* view) {
    PooledFlareRenderer::Render(*static_cast<SceneView*>(view));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507770, nfs::render::eRenderLightFlarePool);
NFS_DIAGNOSTIC_CODE(0x00507770, nfs::render::eRenderLightFlarePool);
NFS_BIND_CODE(0x004fc7b0, nfs::render::PooledFlareRenderer::InitializeRecords);
NFS_DIAGNOSTIC_CODE(0x004fc7b0, nfs::render::PooledFlareRenderer::InitializeRecords);
NFS_BIND_CODE(0x004fc780, nfs::render::PooledFlareRenderer::TakeSlot);
NFS_DIAGNOSTIC_CODE(0x004fc780, nfs::render::PooledFlareRenderer::TakeSlot);

namespace nfs::render {

namespace {
// The pool is zero-filled before startup; neither native callback writes it.
void NFS_THISCALL InitializeLightFlareRecord(void*) {}
void NFS_THISCALL DestroyLightFlareRecord(void*) {}

void DestroyLightFlarePool() {
    ::nfs::array::DestroyElements(
        PooledFlareRenderer::RecordStorage(), 0x30u,
        PooledFlareRenderer::SlotCapacity,
        DestroyLightFlareRecord);
}
}  // namespace

// Native startup slot 0x008861E0 constructs the array before registering cleanup.
int InitializeLightFlarePool() {
    ::nfs::array::ConstructElements(
        PooledFlareRenderer::RecordStorage(), 0x30u,
        PooledFlareRenderer::SlotCapacity,
        InitializeLightFlareRecord, DestroyLightFlareRecord);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyLightFlarePool);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x008861e0, nfs::render::InitializeLightFlarePool);
NFS_DIAGNOSTIC_CODE(0x008861e0, nfs::render::InitializeLightFlarePool);

#endif
