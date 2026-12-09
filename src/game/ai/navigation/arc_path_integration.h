#pragma once

namespace nfs::ai {

// Three consecutive public coordinates consumed by the arc integrator.
struct ArcPathVector { float x, y, z; };
static_assert(sizeof(ArcPathVector) == 12);

// Fixed-step path displacement. The compatibility entry borrows its seven
// argument words: the start-pointer word becomes the rounded projection.
class ArcPathIntegration final {
public:
    static void Integrate(float length, const ArcPathVector* start,
        const ArcPathVector* firstDirection, float heading,
        const ArcPathVector* secondDirection, float turnRate, ArcPathVector* result)
        __attribute__((naked, noipa));
private:
    struct Arguments;
    struct Walk;
    static void IntegrateIncoming(volatile Arguments*)
        __attribute__((noipa, force_align_arg_pointer));
    static void AdvanceSample(volatile Arguments&, Walk&);
};
}  // namespace nfs::ai
