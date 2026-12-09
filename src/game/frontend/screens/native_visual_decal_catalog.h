#pragma once
#include <span>
#include "game/car/parts/native_car_part_resolver.h"
#include <array>
#include <span>

namespace nfs::frontend::native {
// Source-backed category and part-index records; retail artwork remains external.
struct NativeDecalRegion { unsigned category,icon,title; };
std::span<const NativeDecalRegion> NativeDecalRegions();
std::array<NativeDecalRegion,6> NativeDecalLocations(unsigned region);
unsigned NativeDecalSlot(unsigned region,unsigned location);
bool ReadNativeNumberVariants(const NativeCarPartResolver&,std::string_view model,
    std::array<std::vector<int>,2>& variants,std::string& error);
std::vector<int> NativeDecalVariants(const NativeCarPartResolver&,std::string_view model,
                                   unsigned slot,bool named);
}
