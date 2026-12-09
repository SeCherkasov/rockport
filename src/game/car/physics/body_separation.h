#pragma once

#include "core/original.h"

namespace nfs::car {
struct RigidBody;
bool SeparateBodies(void*, unsigned char, void*, unsigned char,
                    const float*, float*, float, unsigned char);

// Distributes a contact's separation between two body records, using their
// mobility, closing velocity and mass. Does not own either body.
class BodySeparation {
public:
    explicit BodySeparation(RigidBody& first) : first_(first) {}
    bool Apply(unsigned char firstFixed, RigidBody& second,
               unsigned char secondFixed, const float* direction,
               float* correction, float magnitude, unsigned char pickFirst);

private:
    bool ApplyArguments(unsigned char firstFixed, RigidBody& second,
                        unsigned char secondFixed, const float* direction,
                        float* const& correction, const float& magnitude,
                        const unsigned char& pickFirst);
    friend bool SeparateBodies(void*, unsigned char, void*, unsigned char,
                               const float*, float*, float, unsigned char);
    RigidBody& first_;
};
}  // namespace nfs::car
