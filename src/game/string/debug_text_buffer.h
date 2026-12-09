#pragma once

namespace nfs::string {

class DebugTextBuffer {
public:
    static void SetLevel(unsigned char level);
    static void Append(char ch);
    static void FlushPending();
};

}  // namespace nfs::string
