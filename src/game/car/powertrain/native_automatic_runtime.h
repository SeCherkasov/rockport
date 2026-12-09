#pragma once
namespace nfs::car {
struct EngineSpline;
struct EngineTraffic;
// Publishes numerical interface tables on actual, already constructed state.
void BindEngineNumerics(EngineSpline&);
void BindEngineNumerics(EngineTraffic&);
}
