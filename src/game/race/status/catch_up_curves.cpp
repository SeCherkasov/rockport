#include "game/race/status/race_status.h"
#include "game/string/numbers/number_list.h"

namespace nfs::race {
void RaceStatus::ReadCatchUpCurves(const char* first, const char* second) {
    catchUp.factor.count = ::nfs::str::numbers::NumberList::Parse(first, catchUp.factor.samples, 11);
    catchUp.divisor.count = ::nfs::str::numbers::NumberList::Parse(second, catchUp.divisor.samples, 11);
}
}
