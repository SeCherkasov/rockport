#include "game/car/parts/car_part_cull_geometry.h"

#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::car {

// These rows are mutable: the culler normalizes their directions in place and
// temporarily adjusts a plane limit while testing the point.
constinit CarPartCullGeometry::Row CarPartCullGeometry::rows_[rowCount] = {
    {0u, copy::leftFrontTireCullPartName.text, 0u, 3,
     {{{-0.01f, -1.0f, 0.0f}, 0u},
      {{0.0f, 0.0f, 1.0f}, 0u},
      {{-0.707f, 0.0f, 0.707f}, 0u}},
     {0.1f, 0.42f, -0.298f}, 0u},
    {1u, copy::rightFrontTireCullPartName.text, 0u, 3,
     {{{-0.01f, 1.0f, 0.0f}, 0u},
      {{0.0f, 0.0f, 1.0f}, 0u},
      {{-0.707f, 0.0f, 0.707f}, 0u}},
     {0.1f, 0.42f, -0.298f}, 0u},
    {2u, copy::rightRearTireCullPartName.text, 0u, 3,
     {{{0.01f, 1.0f, 0.0f}, 0u},
      {{0.0f, 0.0f, 1.0f}, 0u},
      {{0.707f, 0.0f, 0.707f}, 0u}},
     {0.1f, 0.42f, -0.298f}, 0u},
    {3u, copy::leftRearTireCullPartName.text, 0u, 3,
     {{{0.01f, -1.0f, 0.0f}, 0u},
      {{0.0f, 0.0f, 1.0f}, 0u},
      {{0.707f, 0.0f, 0.707f}, 0u}},
     {0.1f, 0.42f, -0.298f}, 0u},
    {4u, copy::leftFrontBrakeCullPartName.text, 1u, 2,
     {{{0.22f, -1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u}},
     {0.0f, 0.05f, 0.0f}, 0u},
    {5u, copy::rightFrontBrakeCullPartName.text, 1u, 2,
     {{{0.22f, 1.0f, 0.0f}, 0u},
      {{-0.22f, 1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u}},
     {0.0f, 0.05f, 0.0f}, 0u},
    {6u, copy::rightRearBrakeCullPartName.text, 1u, 2,
     {{{0.22f, 1.0f, 0.0f}, 0u},
      {{-0.22f, 1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u}},
     {0.0f, 0.05f, 0.0f}, 0u},
    {7u, copy::leftRearBrakeCullPartName.text, 1u, 2,
     {{{0.22f, -1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u},
      {{-0.22f, -1.0f, 0.0f}, 0u}},
     {0.0f, 0.05f, 0.0f}, 0u},
    {8u, copy::frontSideCullPartName.text, 0u, 1,
     {{{-1.0f, 0.0f, 0.0f}, 0u},
      {{-1.0f, 0.0f, 0.0f}, 0u},
      {{-1.0f, 0.0f, 0.0f}, 0u}},
     {0.0f, 0.0f, 0.0f}, 0u},
    {9u, copy::rearSideCullPartName, 0u, 1,
     {{{1.0f, 0.0f, 0.0f}, 0u},
      {{-1.0f, 0.0f, 0.0f}, 0u},
      {{-1.0f, 0.0f, 0.0f}, 0u}},
     {0.0f, 0.0f, 0.0f}, 0u},
    {10u, copy::rdata_008B536C.field_04, 1u, 2,
     {{{-0.07f, 0.0f, 1.0f}, 0u},
      {{0.07f, 0.0f, 1.0f}, 0u},
      {{0.07f, 0.0f, 1.0f}, 0u}},
     {0.05f, 0.05f, 0.0f}, 0u},
};

}  // namespace nfs::car
