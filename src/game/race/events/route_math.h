#pragma once
#include "game/math/calculation.h"
namespace nfs::race {
float RouteStraightSquare(const float* start, const float* goal);
float RouteStoredSum(float first, float second);
float RouteStoredDifference(float first, float second);
float RouteSpan(int words, float scale);
float RouteStep(float position, float span, float one, float floor);
math::Calculation RouteAddWeight(math::Calculation sum, int weight, float scale);
bool RouteWeightScale(math::Calculation sum, float gap, float factor, int& result);
float RouteRaceTotal(int additionalLaps, float excludingFirst, float excludingLast);
void RemapRoutePosition(const void* source, void* output);
float RouteHeadingTurns(float bias, float rotation, float scale);
} // namespace nfs::race
