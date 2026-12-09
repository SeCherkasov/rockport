#pragma once

namespace nfs::lua {

// Script selectors choose the first player for zero and the last for every
// other value; they are not player indices.
class PlayerAIControl {
public:
    static void Force(int selector);
    static void Clear(int selector);

private:
    static void* SelectPlayer(int selector);
    static void* ResolveControl(void* player);
    static void SetForced(int selector, bool forced);
};

}  // namespace nfs::lua
