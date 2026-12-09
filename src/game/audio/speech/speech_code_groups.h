#pragma once
namespace nfs::audio {
class SpeechCodeGroups final {
public:
    // Group four searches groups zero through three; other indices keep native arithmetic.
    static unsigned char Contains(unsigned code, int group);
    // Remove all matching requests from the four code groups.
    static bool __attribute__((force_align_arg_pointer)) RemoveCode(unsigned code);
};
}
