#pragma once

#include <cstddef>

namespace nfs::thread {

// Calibration and cached processor description used by the thread library.
class ProcessorClock {
public:
    static unsigned RegistryMhz();
    static long long __attribute__((naked, noipa)) Counter();
    static long long __attribute__((naked, noipa)) CounterFrequency();
    static unsigned long long __attribute__((naked, noipa)) SpinForTicks(unsigned long long span);
    static const char* Name();
    static int Probe();
    static int MeasureSpinCost();
    static long long Frequency();

private:
    struct CalibrationData {
        long long frequency;
        unsigned features;
        unsigned processorCount;
        union {
            unsigned identityBits;
            struct {
                unsigned char family;
                unsigned char model;
                unsigned char stepping;
                unsigned char vendorFlags;
            };
        };
        char vendor[13];
        unsigned char unk_21[3];
        char processorName[12];
        unsigned char unk_30[8];
    };

    static_assert(sizeof(CalibrationData) == 0x38);
    static_assert(offsetof(CalibrationData, frequency) == 0x00);
    static_assert(offsetof(CalibrationData, features) == 0x08);
    static_assert(offsetof(CalibrationData, processorCount) == 0x0c);
    static_assert(offsetof(CalibrationData, identityBits) == 0x10);
    static_assert(offsetof(CalibrationData, family) == 0x10);
    static_assert(offsetof(CalibrationData, model) == 0x11);
    static_assert(offsetof(CalibrationData, stepping) == 0x12);
    static_assert(offsetof(CalibrationData, vendorFlags) == 0x13);
    static_assert(offsetof(CalibrationData, vendor) == 0x14);
    static_assert(offsetof(CalibrationData, processorName) == 0x24);

    static CalibrationData& Calibration() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return calibration_;
#else
        return *reinterpret_cast<CalibrationData*>(0x009bb0c8u);
#endif
    }

    static unsigned char& FrequencyInitialized() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return initialized_;
#else
        return *reinterpret_cast<unsigned char*>(0x009bb100u);
#endif
    }

    static CalibrationData calibration_;
    // Set before Probe(); clearing calibration must leave this flag intact.
    static unsigned char initialized_;
};

}  // namespace nfs::thread
