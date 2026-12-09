#include "game/frontend/screens/main_menu_transition.h"
#include "game/render/device/render_settings_policy.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

struct CarEnvironmentMapCue {};

template <class Source>
int ReadCueLimit(Source source) {
    return *reinterpret_cast<const int*>(source.Address());
}

int ReadCueLimit(CarEnvironmentMapCue) {
    return render::RenderSettingsPolicy::CarEnvironmentMapLimit();
}

// Same fifth slot as PlayWithGlobalCue, but the two values are whole numbers the
// original turns into floats with fild rather than constants it pushes as bits.
// The word at 0x0091CA20 points at a pointer, and the field is read from what
// that one points at: `mov edx,[0x91ca20]; mov edx,[edx]; fild [edx+Field]`
// (0x0050FA50..0x0050FA58) -- two loads before the field, not one.
template <unsigned Field, auto Source>
void NFS_THISCALL PlayWithIntCue(void* self) {
    float cue = static_cast<float>(
        At<int>(**reinterpret_cast<void***>(NFS_AT(bss_0091CA20)), Field));
    float second = static_cast<float>(ReadCueLimit(Source));
    void* sub = static_cast<unsigned char*>(self) + 0x5c;
    void** vtable = *reinterpret_cast<void***>(sub);
    reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned, float, unsigned,
                                           float, unsigned)>(vtable[4])(
        sub, 0u, second, 0x3f800000u, cue, 0x43200000u);
}

// The object in the field is released through its first virtual and the
// field is cleared. Two spellings of it are in the image: in half the
// copies the test jumps over the clearing store, in the other half it jumps
// onto it. Both leave the field zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <unsigned Field>
void NFS_THISCALL ReleaseSlot(void* self) {
    void* held = At<void*>(self, Field);
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    At<void*>(self, Field) = nullptr;
}
// Five arguments come in, one of them is looked at, and seven go out. The first
// argument goes out twice, as it does in the original.
template <unsigned Third, unsigned Fourth, unsigned Fifth, unsigned Sixth,
          unsigned Seventh>
void NFS_STDCALL NotifySevenIfMagic(unsigned first, unsigned key, unsigned,
                                    unsigned, unsigned) {
    if (key != 0xc407210u) {
        return;
    }
    ::nfs::frontend::MainMenuTransition::RequestWords(first, first, Third, Fourth, Fifth,
                                         Sixth, Seventh);
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0050fa50, nfs::shape4::PlayWithIntCue<0x58u, NFS_COPY_LOCATION(data_00901890)>);
NFS_DIAGNOSTIC_CODE(0x0050fa50, nfs::shape4::PlayWithIntCue<0x58u, NFS_COPY_LOCATION(data_00901890)>);
NFS_BIND_CODE(0x0050fac0, nfs::shape4::PlayWithIntCue<0x68u, NFS_COPY_LOCATION(data_009018A0)>);
NFS_DIAGNOSTIC_CODE(0x0050fac0, nfs::shape4::PlayWithIntCue<0x68u, NFS_COPY_LOCATION(data_009018A0)>);
NFS_BIND_CODE(0x0050fb80, nfs::shape4::PlayWithIntCue<0x8u, nfs::shape4::CarEnvironmentMapCue{}>);
NFS_DIAGNOSTIC_CODE(0x0050fb80, nfs::shape4::PlayWithIntCue<0x8u, nfs::shape4::CarEnvironmentMapCue{}>);
NFS_BIND_CODE(0x0050fdf0, nfs::shape4::PlayWithIntCue<0x44u, NFS_COPY_LOCATION(data_0090187C)>);
NFS_DIAGNOSTIC_CODE(0x0050fdf0, nfs::shape4::PlayWithIntCue<0x44u, NFS_COPY_LOCATION(data_0090187C)>);
NFS_BIND_CODE(0x0050ffa0, nfs::shape4::PlayWithIntCue<0x24u, NFS_COPY_LOCATION(data_0090185C)>);
NFS_DIAGNOSTIC_CODE(0x0050ffa0, nfs::shape4::PlayWithIntCue<0x24u, NFS_COPY_LOCATION(data_0090185C)>);
NFS_BIND_CODE(0x005321c0, nfs::shape4::NotifySevenIfMagic<0x2251u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x005321c0, nfs::shape4::NotifySevenIfMagic<0x2251u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_BIND_CODE(0x00542fd0, nfs::shape4::NotifySevenIfMagic<0x2251u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00542fd0, nfs::shape4::NotifySevenIfMagic<0x2251u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_BIND_CODE(0x00543030, nfs::shape4::NotifySevenIfMagic<0x411u, 0x0u, 0x0u, 0x3a2be557u, 0x8867412du>);
NFS_DIAGNOSTIC_CODE(0x00543030, nfs::shape4::NotifySevenIfMagic<0x411u, 0x0u, 0x0u, 0x3a2be557u, 0x8867412du>);
NFS_BIND_CODE(0x00543090, nfs::shape4::NotifySevenIfMagic<0x31u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00543090, nfs::shape4::NotifySevenIfMagic<0x31u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_BIND_CODE(0x005430f0, nfs::shape4::NotifySevenIfMagic<0x61u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x005430f0, nfs::shape4::NotifySevenIfMagic<0x61u, 0x0u, 0x0u, 0x0u, 0x0u>);
NFS_BIND_CODE(0x007a4af0, nfs::shape4::ReleaseSlot<0x1c0u>);
NFS_DIAGNOSTIC_CODE(0x007a4af0, nfs::shape4::ReleaseSlot<0x1c0u>);

}  // namespace
