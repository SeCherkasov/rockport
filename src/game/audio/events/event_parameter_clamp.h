#pragma once

namespace nfs::audio {
// SNDAEMSI parameter record: byte gate/count, signed bound pairs,
// a notification header and the associated values occupy one packed record.
class EventParameterClamp final {
public:
    static int Update(void* record) __attribute__((naked, noipa));
private:
    // Return the held record in EAX and the final value cursor in EDX.
    static unsigned long long ClampValues(unsigned record, unsigned values)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
