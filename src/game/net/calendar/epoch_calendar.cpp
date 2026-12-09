#include "game/net/calendar/epoch_calendar.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/location.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {

// Borrow the output and keep the original arithmetic widths and store order.
// The two table pairs are the existing parameter and HTTP specializations.
template <auto Tables>
struct CalendarSplit {
    int* fields;
    int inDay;
    int year = 1970;
    int left;
    int lengthOfYear;

    CalendarSplit(int* output, int clock, int days)
        : fields(output), inDay(clock), left(days) {}

    void WriteClock() {
        fields[0] = inDay % 60;
        inDay /= 60;
        fields[1] = inDay % 60;
        fields[2] = inDay / 60;
    }

    void LocateYear() {
        for (;;) {
            const bool leap =
                (year & 3) == 0 && (year % 100 != 0 || year % 400 == 0);
            lengthOfYear = leap ? 366 : 365;
            if (left < lengthOfYear) {
                break;
            }

            int candidate = year + left / 366;
            if (candidate == year) {
                ++candidate;
            }

            const int here = year - 1;
            const int there = candidate - 1;
            int step = (year - candidate) * 365;
            step += here / 400;
            step -= there / 400;
            step -= here / 100;
            step += there / 100;
            step += here / 4;
            step -= there / 4;

            left += step;
            year = candidate;
        }
    }

    int* WriteDate() {
        fields[5] = year - 1900;
        fields[7] = left;
        fields[4] = 0;

        // One base, as the original spells it: `(x & 1) * 3 << 4` added to the
        // pair of twelve-word tables this copy was compiled against. Written as a
        // choice between two literals GCC names the second table too, and the
        // image never does.
        const int* length = ::nfs::OpaqueAt<const int>(Tables.Address()) +
                            static_cast<unsigned>(lengthOfYear & 1) * 0xcu;
        int month = 0;
        while (left >= *length) {
            left -= *length;
            ++month;
            fields[4] = month;
            ++length;
        }

        fields[8] = 0;
        fields[3] = left + 1;
        return fields;
    }
};

template <auto Tables>
int* NFS_REGPARM3 SplitCalendar(unsigned seconds, int, int, int* fields) {
    const unsigned days = seconds / 86400u;
    CalendarSplit<Tables> split{fields, static_cast<int>(seconds % 86400u),
                                static_cast<int>(days)};
    split.WriteClock();
    split.LocateYear();
    return split.WriteDate();
}

template <auto Tables>
struct CalendarSearch {
    const int* wanted;
    unsigned low = 0u;
    unsigned high = 0xffffffffu;
    unsigned middle = 0u;
    int difference = 0;
    int split[9];

    explicit CalendarSearch(const int* input) : wanted(input) {}

    void SplitMidpoint() {
        middle = (low & high & 1u) + (high >> 1) + (low >> 1);
        SplitCalendar<Tables>(middle, 0, 0, split);
    }

    void CompareWanted() {
        difference = split[5] - wanted[5];
        if (difference == 0) {
            difference = split[4] - wanted[4];
        }
        if (difference == 0) {
            difference = split[3] - wanted[3];
        }
        if (difference == 0) {
            difference = split[2] - wanted[2];
        }
        if (difference == 0) {
            difference = split[1] - wanted[1];
        }
        if (difference == 0) {
            difference = split[0] - wanted[0];
        }
    }

    void RefineBounds() {
        if (difference > 0) {
            high = middle - 1u;
        } else {
            low = middle + 1u;
        }
    }
};

template <auto Tables>
unsigned SearchCalendar(const int* wanted) {
    CalendarSearch<Tables> search{wanted};
    for (;;) {
        search.SplitMidpoint();
        search.CompareWanted();
        if (search.difference == 0) {
            break;
        }
        if (search.low == search.high) {
            break;
        }
        search.RefineBounds();
        if (search.low > search.high) {
            break;
        }
    }
    return search.difference != 0 ? 0u : search.middle;
}

}  // namespace

int* NFS_REGPARM3 EpochCalendar::SplitParameterTime(unsigned seconds, int, int, int* fields) {
    return SplitCalendar<NFS_COPY_LOCATION(rdata_008C6730)>(seconds, 0, 0, fields);
}

unsigned EpochCalendar::FindParameterTime(const int* wanted) {
    return SearchCalendar<NFS_COPY_LOCATION(rdata_008C6730)>(wanted);
}

int* NFS_REGPARM3 EpochCalendar::SplitHttpTime(unsigned seconds, int, int, int* fields) {
    return SplitCalendar<NFS_COPY_LOCATION(rdata_008C74C8, 0x8)>(seconds, 0, 0, fields);
}

unsigned EpochCalendar::FindHttpTime(const int* wanted) {
    return SearchCalendar<NFS_COPY_LOCATION(rdata_008C74C8, 0x8)>(wanted);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a140, nfs::net::EpochCalendar::SplitParameterTime);
NFS_DIAGNOSTIC_CODE(0x0083a140, nfs::net::EpochCalendar::SplitParameterTime);
NFS_BIND_CODE(0x0083a290, nfs::net::EpochCalendar::FindParameterTime);
NFS_DIAGNOSTIC_CODE(0x0083a290, nfs::net::EpochCalendar::FindParameterTime);
NFS_BIND_CODE(0x00854320, nfs::net::EpochCalendar::SplitHttpTime);
NFS_DIAGNOSTIC_CODE(0x00854320, nfs::net::EpochCalendar::SplitHttpTime);
NFS_BIND_CODE(0x00854470, nfs::net::EpochCalendar::FindHttpTime);
NFS_DIAGNOSTIC_CODE(0x00854470, nfs::net::EpochCalendar::FindHttpTime);
