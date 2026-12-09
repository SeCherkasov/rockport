#pragma once

namespace nfs::runtime {
// Native finite/classification predicates, including the CRT class bit values.
class DoubleClassification {
public:
    static int IsFinite(double value) __attribute__((noipa));
    static int IsNaN(double value) __attribute__((noipa));
    static int Classify(double value) __attribute__((noipa));
};
}  // namespace nfs::runtime
