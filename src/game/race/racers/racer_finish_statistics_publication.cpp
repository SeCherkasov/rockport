#include "game/race/racers/racer_finish_statistics_internal.h"

namespace nfs::race::detail {
namespace {
// Address arithmetic is explicitly x86 DWORD arithmetic: a callback-provided
// column or lap is not converted into C++ array bounds or pointer subtraction.
volatile FinishWord& LapCell(RaceStatus& race, unsigned row, unsigned column) {
    const unsigned base = reinterpret_cast<unsigned>(&race.resetGridWords[0]);
    const unsigned address = base + ((row * 16u + column) * 4u);
    return *reinterpret_cast<volatile FinishWord*>(address);
}
}  // namespace

void PublishLapStatistics(volatile RacerInfo& racer, const FinishStatistics& values,
                          int rows) {
    long double sum = 0.0L;
    unsigned row = static_cast<unsigned>(racer.lapIndex);
    RaceStatus& grid = *CurrentFinishRace();
    if (rows > 0) {
        const unsigned column = racer.index;
        int walked = 0;
        for (;;) {
            const unsigned cell = LapCell(grid, static_cast<unsigned>(walked), column);
            if (EmptyFinishCell(cell)) {
                row = static_cast<unsigned>(walked);
                break;
            }
            ++walked;
            sum += FinishFloat(cell);
            if (walked >= rows) break;
        }
    }
    const unsigned column = racer.index;
    LapCell(grid, row, column) = RoundFinishTime(FinishFloat(values.projected) - sum);
}

void PublishProgressStatistics(volatile RacerInfo& racer, const FinishStatistics& values) {
    const long double measure = racer.finishStatisticsCutShort != 0 ?
        static_cast<long double>(FinishFloat(values.progress)) : 1.0L;
    static constexpr float fractions[4] = {0.2f, 0.4f, 0.6f, 0.8f};
    for (unsigned step = 0; step != 4; ++step) {
        const bool reached = (FinishCompare(measure, fractions[step]) & 0x0100u) == 0;
        const unsigned mark = FinishBits(racer.progressTimes[step]);
        if (EmptyFinishCell(mark)) {
            const unsigned time = reached ? RoundFinishTime(
                static_cast<long double>(FinishFloat(values.projected)) * fractions[step]) : 0u;
            PublishFinishBits(racer.progressTimes[step], time);
        }
        // Position publication is independent of whether this mark was reached.
        if (racer.progressPositions[step] == 0) {
            racer.progressPositions[step] = racer.position;
        }
    }
}
}  // namespace nfs::race::detail
