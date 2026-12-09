#pragma once

namespace nfs::anim {

struct FixedAnimationKind {
    const char* name;
    unsigned short unknown04;
    unsigned short unknown06;
    unsigned short unknown08;
    unsigned short code;
};

class FixedAnimationKinds {
public:
    static FixedAnimationKind* At(unsigned short code);
    static FixedAnimationKind* Find(const char* name);

    static int Initialize();
    static void Release();
};

}  // namespace nfs::anim
