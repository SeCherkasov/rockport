#include "game/runtime/lifecycle_callbacks.h"
#include "game/runtime/floating_point_environment.h"

namespace nfs::runtime {
int RunStartupCallbacks();

void LifecycleCallbacks::RunPlain(Plain** first, Plain** last) {
    Plain** volatile cursor = first;
    Plain** volatile end = last;
    while (reinterpret_cast<unsigned>(cursor) < reinterpret_cast<unsigned>(end)) {
        // The presence test and invocation are separate reads, even when a
        // callback rewrites the table. Keep the cursor visible across calls.
        if (*reinterpret_cast<Plain* volatile*>(cursor) != nullptr)
            (*reinterpret_cast<Plain* volatile*>(cursor))();
        cursor = reinterpret_cast<Plain**>(reinterpret_cast<unsigned>(cursor) + 4u);
    }
}
int LifecycleCallbacks::RunChecked(Checked** first, Checked** last) {
    Checked** volatile cursor = first;
    Checked** volatile end = last;
    int answer = 0;
    while (reinterpret_cast<unsigned>(cursor) < reinterpret_cast<unsigned>(end)) {
        if (answer != 0) break;
        if (*reinterpret_cast<Checked* volatile*>(cursor) != nullptr)
            answer = (*reinterpret_cast<Checked* volatile*>(cursor))();
        cursor = reinterpret_cast<Checked**>(reinterpret_cast<unsigned>(cursor) + 4u);
    }
    return answer;
}
int RuntimeInitializers::Run(int argument) {
    FloatingPointEnvironment::InitializeRuntime(argument);
    return RunStartupCallbacks();
}
}
