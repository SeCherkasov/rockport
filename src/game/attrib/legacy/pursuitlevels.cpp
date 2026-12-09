#include "core/original_data/shared/shared_numeric_constants.h"
// 0x005A3C30 -- which milestone of one pursuit statistic has been reached.
//
// Every pursuit statistic the game tracks -- length, cops involved, cops
// destroyed, bounty and the rest -- has a collection of fifteen thresholds
// in the attribute database, named after the statistic itself. This body
// binds that collection and walks the thresholds until the current value
// stops reaching one, answering the 1-based index of the last one reached,
// or 0x10 when even the first is out of range.
//
// Each statistic is kept twice: a lifetime total under the plain name and a
// per-pursuit tally under the same name with `_in_pursuit` appended. Which
// of the pair is asked for is the second argument, and it picks both the
// collection name (the switch at 0x005A3C5F) and the source of the current
// value (0x005A3E19).
//
// Convention: `this` arrives in ecx (`mov edi,ecx` at 0x005A3C57) and the
// body ends on `ret 0x8` at 0x005A3ED7 -- thiscall with two stack arguments.
// The first is the statistic's index, read as a word at 0x005A3C4F; the
// second is the flag, read as a byte at 0x005A3C49. The answer is ebp, set
// to 0x10 at 0x005A3DFC and to i+1 at 0x005A3EAF.
//
// The SEH frame (0x005A3C30..0x005A3C3E, the state word at 0x005A3DF4 and
// 0x005A3EB6, the unregistration at 0x005A3ECD) is scaffolding of the C++
// exception machinery -- it exists to release the handle when a throw
// crosses this frame -- and has no source form; the module is built
// -fno-exceptions, and the ordinary paths release the handle themselves.

#include "core/hook.h"
#include "game/attrib/original_data/low_rdata.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// Both are read out of .rdata at the point of use, at 0x005A3E73 and
// 0x005A3E79; the barrier keeps our loads in the same place.
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

constexpr auto kThousandsScale = NFS_DATA_LOCATION(sharedFloat4000);  // 4000.0f
constexpr auto kRoundingHalf = NFS_DATA_LOCATION(sharedGeneralHalf);  // 0.5f

// The attribute holding one threshold. The same number is the class key of
// the collection bound at 0x005A3DE9 -- 0x00511330 is
// ValueCount<0xF9A7D5F7> -- so the two agree by construction.
constexpr unsigned kThresholdKey = 0xf9a7d5f7u;

// The count the collection is required to have. A collection of any other
// length is refused outright at 0x005A3E10 rather than walked short.
constexpr int kThresholdCount = 0xf;

// The answer when no threshold is reached, 0x005A3DFC.
constexpr int kNoLevel = 0x10;

// The lifetime totals are not a plain table: 0x005999F0 special-cases two of
// the ten indices and reads the rest out of the array at this+0xB44. The
// per-pursuit tallies are a flat table of 8-byte entries at this+0xB68 whose
// first word is the value (0x005A3E2D).
constexpr unsigned kLifetimeTableAt = 0xb44u;
constexpr unsigned kPursuitTableAt  = 0xb68u;

using HashTextFn     = unsigned(const char*);
using ValueCountFn   = unsigned NFS_THISCALL(CollectionHandle*);
using DefaultValueFn = void*(unsigned);
using ReleaseFn      = void NFS_THISCALL(CollectionHandle*);
using LifetimeFn     = int NFS_THISCALL(void*, int);

unsigned Hash(const char* name) {
    return ::nfs::Named<HashTextFn>(&::nfs::HashString)(name);
}

unsigned ThresholdCount(CollectionHandle* handle) {
    return ::nfs::CodeAt<ValueCountFn>(0x00511330u)(handle);
}

// One threshold, with the fallback the original writes out on both arms of
// the scaling test.
const float* Threshold(CollectionHandle* handle, int index) {
    void* value = handle->ValuePointer(kThresholdKey, index);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    return static_cast<const float*>(value);
}

}  // namespace

int NFS_THISCALL PursuitLevelOfStat_5a3c30(void* self, int which,
                                           unsigned char lifetime) {
    // 0x005A3C5F. The dispatch is over an unsigned index, so a negative one
    // lands on the default at 0x005A3DDE along with everything past nine.
    // MSVC duplicated the hash call into both arms of every case; kept that
    // way, one call site per string, because that is what the bytes are.
    unsigned key = 0;
    switch (static_cast<unsigned>(which)) {
    case 0:  // 0x005A3C66
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::Duration()); }  // 'pursuit_length'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::DurationInPursuit()); }  // '..._in_pursuit'
        break;
    case 1:  // 0x005A3C8E
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::PoliceInvolved()); }  // 'cops_involved'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::PoliceInPursuit()); }
        break;
    case 2:  // 0x005A3CB6
        if (lifetime) { key = Hash(Text(NFS_AT(copsDamagedStatName))); }  // 'cops_damaged'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::PoliceDamagedInPursuit()); }
        break;
    case 3:  // 0x005A3CDE
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::PoliceDestroyed()); }  // 'cops_destroyed'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::PoliceDestroyedInPursuit()); }
        break;
    case 4:  // 0x005A3D06
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::SpikeStripsDodged()); }  // 'tire_spikes_dodged'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::SpikeStripsDodgedInPursuit()); }
        break;
    case 5:  // 0x005A3D2E
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::RoadblocksDodged()); }  // 'roadblocks_dodged'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::RoadblocksDodgedInPursuit()); }
        break;
    case 6:  // 0x005A3D56
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::Helicopters()); }  // 'helis_involved'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::HelicoptersInPursuit()); }
        break;
    case 7:  // 0x005A3D9A -- the table at 0x005A3EDC puts this case after
             // the next one in the image; the index is what it is.
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::CostToState()); }  // 'cost_to_state'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::CostToStateInPursuit()); }
        break;
    case 8:  // 0x005A3D78
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::Infractions()); }  // 'total_infractions'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::InfractionsInPursuit()); }
        break;
    case 9:  // 0x005A3DBC
        if (lifetime) { key = Hash(::nfs::attrib::pursuit_stat_names::Bounty()); }  // 'bounty'
        else          { key = Hash(::nfs::attrib::pursuit_stat_names::BountyInPursuit()); }
        break;
    default:  // 0x005A3DDE
        key = 0;
        break;
    }

    // 0x005A3DE0. The handle is the twenty bytes the prologue reserved.
    CollectionHandle handle;
    CollectionHandle::BindFrontend(&handle, key);

    int level = kNoLevel;
    if (handle.collection != nullptr &&
        static_cast<int>(ThresholdCount(&handle)) == kThresholdCount) {
        // 0x005A3E19.
        const int current =
            lifetime != 0
                ? ::nfs::CodeAt<LifetimeFn>(0x005999f0u)(
                      static_cast<unsigned char*>(self) + kLifetimeTableAt,
                      which)
                : At<int>(self, kPursuitTableAt +
                                    static_cast<unsigned>(which) * 8u);

        // 0x005A3E34. The flag is reused here: only the first statistic --
        // the pursuit's length -- is held as a fraction and has to be
        // brought up to the units the thresholds are written in.
        const bool scaled = which == 0;

        // The count is asked again before the loop and once per step
        // (0x005A3E3F and 0x005A3EA4); MSVC folded neither, so neither
        // does this.
        for (int i = 0; i < static_cast<int>(ThresholdCount(&handle)); ++i) {
            const float value = *Threshold(&handle, i);
            // 0x005A3E73 and 0x005A3E8F. Both arms end in the same
            // truncation towards zero -- 0x007C4B80 is _ftol -- and only
            // its low word is compared.
            const int threshold =
                scaled ? static_cast<int>(static_cast<long long>(
                             value * Constant(NFS_LOCATION_ADDRESS(kThousandsScale)) +
                             Constant(NFS_LOCATION_ADDRESS(kRoundingHalf))))
                       : static_cast<int>(static_cast<long long>(value));
            if (current >= threshold) {  // 0x005A3E96, signed
                level = i + 1;
                break;
            }
        }
    }

    // 0x005A3EBE.
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return level;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005a3c30, nfs::attrib::PursuitLevelOfStat_5a3c30);
NFS_DIAGNOSTIC_CODE(0x005a3c30, nfs::attrib::PursuitLevelOfStat_5a3c30);
