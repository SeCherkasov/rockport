#pragma once

namespace nfs::platform {
struct LaunchArguments {
    int count;
    char** values;
    char** environment;
};
int RunWithNativeExceptions(int (*application)(const LaunchArguments&),
                            const LaunchArguments& arguments);
bool PrepareProcess();
bool InitializeRuntime(const LaunchArguments& arguments);
void ShutdownRuntime();
void FinishProcess();

class ProcessSession {
public:
    ProcessSession();
    ~ProcessSession();
    ProcessSession(const ProcessSession&) = delete;
    ProcessSession& operator=(const ProcessSession&) = delete;

    bool IsReady() const { return ready_; }

private:
    bool ready_;
};

class RuntimeSession {
public:
    explicit RuntimeSession(const LaunchArguments& arguments);
    ~RuntimeSession();
    RuntimeSession(const RuntimeSession&) = delete;
    RuntimeSession& operator=(const RuntimeSession&) = delete;

    bool IsReady() const { return ready_; }

private:
    bool ready_;
};
}  // namespace nfs::platform
