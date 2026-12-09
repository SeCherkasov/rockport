#pragma once

namespace nfs::runtime {

// zSim's cached processor calibration; scheduling and timing policy is native.
class ProcessorCalibration final {
public:
    static long long Measure(unsigned sleepMilliseconds);
    static int ReadFrequencyLowWord();

private:
    struct Measurement;
    static long long ReadCached();
    static bool CheckCapabilities(Measurement& measurement);
    static void CaptureScheduling(Measurement& measurement);
    static void MeasureInterval(Measurement& measurement, unsigned sleep_ms);
    static void RestoreScheduling(const Measurement& measurement);
    static long long PublishMeasurement(const Measurement& measurement);
};

}  // namespace nfs::runtime
