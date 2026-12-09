#pragma once

namespace nfs::runtime {
class LifecycleCallbacks {
public:
    using Plain = void();
    using Checked = int();
    static void RunPlain(Plain** first, Plain** last);
    static int RunChecked(Checked** first, Checked** last);
};

class RuntimeInitializers {
public:
    static int Run(int argument);
};
}
