#pragma once
#include "game/time/counter_calibration.h"
#include "game/math/calculation.h"
namespace nfs::time {
void CalibratePerformanceTicker(CounterCalibration&, float span);
math::Calculation ReadStreamingFrameBudget(CounterCalibration&, const volatile int& frames,
                                          const volatile unsigned& started, const volatile unsigned& videoMode,
                                          const volatile float& simulationFrameTime);
unsigned ReadPerformanceTicker(const CounterCalibration&);
math::Calculation PerformanceTickerDifference(CounterCalibration&, unsigned start, unsigned end);
}
