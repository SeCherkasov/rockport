#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera::interface_tables {
namespace detail {

template <typename Record, unsigned Offset, unsigned Slots, auto& Symbol,
          unsigned OriginalAddress>
consteval auto Table() {
    static_assert(Offset % sizeof(NfsCodePtr) == 0);
    static_assert(Slots != 0 && Offset + Slots * sizeof(NfsCodePtr) <= sizeof(Record));
    return copy::Location<Symbol, Offset, OriginalAddress + Offset>{};
}

template <unsigned Offset>
consteval auto Mover() {
    return Table<copy::Rdata_00894E00, Offset, 18, copy::raw::rdata_00894E00,
                 copy::at::rdata_00894E00>();
}

template <unsigned Offset, unsigned Slots>
consteval auto Action() {
    return Table<copy::Rdata_00895120, Offset, Slots, copy::raw::rdata_00895120,
                 copy::at::rdata_00895120>();
}

}  // namespace detail

inline constexpr auto kInputDrivenMover = detail::Mover<0>();
inline constexpr auto kRearviewMirror = detail::Mover<0x48>();
inline constexpr auto kDampedPoseMover = detail::Mover<0x90>();

inline constexpr auto kActionMotion = detail::Action<0, 2>();
inline constexpr auto kDrivePair = detail::Action<0x08, 2>();
inline constexpr auto kDriveListener = detail::Action<0x10, 1>();
inline constexpr auto kDriveHolder = detail::Action<0x14, 7>();
inline constexpr auto kDrive = detail::Action<0x30, 7>();
inline constexpr auto kRoadsideRegistered = detail::Action<0x4c, 2>();
inline constexpr auto kRoadsideHolder = detail::Action<0x54, 7>();
inline constexpr auto kRoadside = detail::Action<0x70, 7>();
inline constexpr auto kTrackRegistered = detail::Action<0x8c, 2>();
inline constexpr auto kTrackHolder = detail::Action<0x94, 7>();
inline constexpr auto kTrack = detail::Action<0xb0, 7>();

inline constexpr auto kShowcaseHolder =
    detail::Table<copy::Rdata_00894C34, 4, 7, copy::raw::rdata_00894C34,
                  copy::at::rdata_00894C34>();
inline constexpr auto kShowcase =
    detail::Table<copy::Rdata_00894C34, 0x20, 7, copy::raw::rdata_00894C34,
                  copy::at::rdata_00894C34>();
inline constexpr auto kIceHolder =
    detail::Table<copy::Rdata_00894C84, 0, 7, copy::raw::rdata_00894C84,
                  copy::at::rdata_00894C84>();
inline constexpr auto kIce =
    detail::Table<copy::Rdata_00894C84, 0x1c, 7, copy::raw::rdata_00894C84,
                  copy::at::rdata_00894C84>();
inline constexpr auto kDebugPose =
    detail::Table<copy::Rdata_00895204, 0, 2, copy::raw::rdata_00895204,
                  copy::at::rdata_00895204>();
inline constexpr auto kDebug =
    detail::Table<copy::Rdata_00895204, 8, 7, copy::raw::rdata_00895204,
                  copy::at::rdata_00895204>();

inline constexpr auto kDerivedWordVector =
    detail::Table<copy::Rdata_008950CC, 0, 6, copy::raw::rdata_008950CC,
                  copy::at::rdata_008950CC>();
inline constexpr auto kDebugWatchCarHolder =
    detail::Table<copy::Rdata_008950CC, 0x30, 2, copy::raw::rdata_008950CC,
                  copy::at::rdata_008950CC>();
inline constexpr auto kRegistryWordVector =
    detail::Table<copy::Rdata_00895298, offsetof(copy::Rdata_00895298, field_04), 6,
                  copy::raw::rdata_00895298, copy::at::rdata_00895298>();

}  // namespace nfs::camera::interface_tables
