#pragma once

#include <cstdint>

namespace nfs::render::preparation_timings {

enum class Stage : unsigned { Model, Sort, Draw, Count };

// These scopes run on the scene-producing thread, before GPU command workers.
// Exclusive time excludes nested scopes, including DrawPending inside Sort.
class Scope {
public:
    explicit Scope(Stage stage);
    ~Scope() {
        if (started_ != 0) Finish();
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    void SetWork(unsigned visited, unsigned emitted = 0) {
        visited_ = visited;
        emitted_ = emitted;
    }

private:
    void Finish();

    Stage stage_;
    unsigned slot_ = ~0u;
    std::uint64_t token_ = 0;
    long long started_ = 0;
    unsigned visited_ = 0;
    unsigned emitted_ = 0;
};

}  // namespace nfs::render::preparation_timings
