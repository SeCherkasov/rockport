#pragma once
#include "game/math/calculation.h"
#include "game/memory/formatting/game_format.h"
namespace nfs::frontend {
struct MilestoneWording {
    virtual ~MilestoneWording() = default;
    virtual bool Headroom(math::Calculation& reading) = 0;
    virtual void Numbers(char* out, double amount, double limit, bool open) = 0;
    virtual void Words(char* out, const char* amount, const char* limit, bool open) = 0;
};
struct MilestoneHeadroom {
    virtual ~MilestoneHeadroom() = default;
    virtual bool Read(math::Calculation&) = 0;
};
// The 599740 text paths share the game's formatter, including its live locale,
// grouping, nonfinite tokens and timing statistics. Only the world reading is
// supplied by the owner of the selected record.
class GameMilestoneWording final : public MilestoneWording {
public:
    GameMilestoneWording(MilestoneHeadroom& source,
                         const memory::GameFormatEnvironment& environment,
                         memory::GameFormatTiming& timing)
        : source_(source), environment_(environment), timing_(timing) {}
    bool Headroom(math::Calculation& value) override { return source_.Read(value); }
    void Numbers(char*, double amount, double limit, bool open) override;
    void Words(char*, const char* amount, const char* limit, bool open) override;
    void Count(char*, int);
private:
    MilestoneHeadroom& source_;
    const memory::GameFormatEnvironment& environment_;
    memory::GameFormatTiming& timing_;
};
void DescribeMilestone(MilestoneWording&, char*, unsigned name, unsigned amount, unsigned limit, unsigned open);
} // namespace nfs::frontend
