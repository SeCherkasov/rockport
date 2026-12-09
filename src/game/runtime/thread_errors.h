#pragma once

namespace nfs::runtime {

// The game retains its numeric error ABI alongside the host's last-error
// word. These values belong to the current native C++ thread.
struct ThreadErrorTextArguments;

class ThreadErrors {
public:
    static int& Number();
    static unsigned& SystemCode();
    static void RecordSystemError(unsigned code);
    static char* Text(int code);
private:
    static char* TextIncoming(const volatile ThreadErrorTextArguments& input);
};

}  // namespace nfs::runtime
