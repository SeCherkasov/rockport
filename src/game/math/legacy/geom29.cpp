#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "game/render/lighting/sun_resources.h"
#include "core/hook.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "core/original_data/shared/objects.h"

// The twenty-ninth slice of the band.
//
// Two marks laid into the list at 0x00916a78, forty and sixty lengths out from
// the anchor the object at 0x00919690 keeps at sixty-four. The list holds up to
// fifty entries of forty-eight bytes each, the count lives at 0x00916018 and is
// cleared once a frame elsewhere, and each entry's colour goes into the
// separate table at 0x00915aa8. An entry carries three floats at sixteen and
// two bytes at forty-four: a kind of twenty-one and a two.
//
// The two directions come from different places — the first from the object at
// 0x009b392c and the second from the one at 0x00916054 — but only the first has
// its length worked out. The second is scaled by that same reciprocal, so it is
// brought to unit length only if the two happen to be equally long. That is
// what the original does and it is left alone.
//
// The reciprocal is used at stack width for the first of the six components and
// through a float for the other five, which is the shape the original's spill
// gives it.

// Проверено стендом (tests/diff/geom29_diff.cpp), 602 разбора, расхождений
// нет. До правки округлений их было 19, и все девятнадцать — в первой
// составляющей обеих отметок.
//
// Разложить эти девятнадцать по одному месту не вышло, и это стоит записать:
// снятое поодиночке округление даёт 0, 0, 2 и 0 (обратная величина, первая
// составляющая от неё, первое произведение, сама отметка), а вместе они дают
// девятнадцать. Ширина здесь идёт по цепочке из четырёх шагов, и потерять её
// можно на любом; ни один из четырёх поэтому не «лишний».
//
//   вторая и третья составляющие округлены        45
//   предел списка сверен как «меньше»             64
//   первое произведение не округлено               2
//   обратная величина не округлена                 0
//   первая составляющая от округлённой обратной    0
//   первая отметка не округлена                    0

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3 -- neither over an expression made of floats, where
// there is nothing to narrow by the language, nor over a wider one, where GCC
// performs some of the conversions and drops others. The volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// A mark at each of the two places, added to the list unless it is already
// fifty long.
void PlotAnchorMarks() {
    const void* const second = Global<const void*>(NFS_ADDR(::nfs::render::SunResources::CurrentRecordSlot()));
    if (second == nullptr) { return; }

    const void* const owner = ::nfs::render::CurrentSkyLightingState();
    const float leadFirst = At<float>(owner, 0x170);
    const float acrossFirst = At<float>(owner, 0x174);
    const float throughFirst = At<float>(owner, 0x178);

    const void* const anchor = NFS_OBJ(bss_00919650, .field_40);
    const float placeLead = At<float>(anchor, 0x40);
    const float placeAcross = At<float>(anchor, 0x44);
    const float placeThrough = At<float>(anchor, 0x48);

    unsigned count = ::nfs::render::PooledFlareRenderer::Control().count;

    const long double inverseWide =
        Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) /
        SquareRoot((throughFirst * Wide(throughFirst) +
                    acrossFirst * Wide(acrossFirst)) +
                   leadFirst * Wide(leadFirst));
    // `fst [esp+0xc]` at 0x005038A1: the narrow copy goes to memory and the
    // wide one stays on the register stack for the very next multiply.
    const float inverse = Narrow(inverseWide);

    const float alongLead = Narrow(inverseWide * leadFirst);
    // `fstp st(2)` at 0x005038B1 and `fmul [esp+0x38]` at 0x005038B9: neither
    // of these two ever reaches memory.
    const long double alongAcross = inverse * Wide(acrossFirst);
    const long double alongThrough = inverse * Wide(throughFirst);

    const float scaledLead = Narrow(alongLead * Constant(NFS_AT_INT(rdata_00899C90)));
    const float scaledAcross = Narrow(alongAcross * Constant(NFS_AT_INT(rdata_00899C90)));
    const long double scaledThrough = alongThrough * Constant(NFS_AT_INT(rdata_00899C90));

    const float markLead = Narrow(scaledLead + Wide(placeLead));
    const float markAcross = Narrow(scaledAcross + Wide(placeAcross));
    const long double markThrough = scaledThrough + placeThrough;

    if (count != ::nfs::render::PooledFlareRenderer::SlotCapacity) {
        char* const entry = ::nfs::render::PooledFlareRenderer::RecordStorage(count);
        ::nfs::render::PooledFlareRenderer::SetViewMask(count, 0xfeu);
        ++count;
        ::nfs::render::PooledFlareRenderer::Control().count = count;

        if (entry != nullptr) {
            At<float>(entry, 0x18) = markThrough;
            At<float>(entry, 0x10) = markLead;
            At<unsigned char>(entry, 0x2d) = 2;
            At<float>(entry, 0x14) = markAcross;
            At<unsigned char>(entry, 0x2c) = 0x15;
        }
    }

    const float leadSecond = At<float>(second, 0x20);
    const float acrossSecond = At<float>(second, 0x24);
    const float throughSecond = At<float>(second, 0x28);

    // The second triple takes the reciprocal from memory for all three of its
    // components -- `fld [esp+0xc]` at 0x00503945 -- so unlike the first one
    // its lead is worked out at four bytes as well.
    const float alongLeadSecond = Narrow(inverse * Wide(leadSecond));
    const long double alongAcrossSecond = inverse * Wide(acrossSecond);
    const long double alongThroughSecond = inverse * Wide(throughSecond);

    const float scaledLeadSecond = Narrow(alongLeadSecond * Constant(NFS_AT_INT(sharedNumeric60)));
    const float scaledAcrossSecond =
        Narrow(alongAcrossSecond * Constant(NFS_AT_INT(sharedNumeric60)));
    const long double scaledThroughSecond =
        alongThroughSecond * Constant(NFS_AT_INT(sharedNumeric60));

    const float markLeadSecond = Narrow(scaledLeadSecond + Wide(placeLead));
    const float markAcrossSecond = Narrow(scaledAcrossSecond + Wide(placeAcross));
    const long double markThroughSecond = scaledThroughSecond + placeThrough;

    if (count != ::nfs::render::PooledFlareRenderer::SlotCapacity) {
        char* const entry = ::nfs::render::PooledFlareRenderer::RecordStorage(count);
        ::nfs::render::PooledFlareRenderer::SetViewMask(count, 0xfc00f6u);
        ++count;
        ::nfs::render::PooledFlareRenderer::Control().count = count;

        if (entry != nullptr) {
            At<float>(entry, 0x18) = markThroughSecond;
            At<unsigned char>(entry, 0x2d) = 2;
            At<float>(entry, 0x10) = markLeadSecond;
            At<float>(entry, 0x14) = markAcrossSecond;
            At<unsigned char>(entry, 0x2c) = 0x15;
        }
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00503830, nfs::math::PlotAnchorMarks);
NFS_DIAGNOSTIC_CODE(0x00503830, nfs::math::PlotAnchorMarks);
