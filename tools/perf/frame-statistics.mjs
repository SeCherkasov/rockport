import assert from 'node:assert/strict';

// Integer nanosecond inputs; nearest-rank percentiles and reciprocal of the
// arithmetic mean of the slowest ceil(N/100) frames define 1% low here.
export function statistics(intervals, endTimes = null) {
  if (!intervals.length) throw new Error('No complete frame intervals');
  if (intervals.some((n) => typeof n !== 'bigint' || n <= 0n))
    throw new Error('Frame intervals must be positive integer nanoseconds');
  if (
    endTimes &&
    (endTimes.length !== intervals.length ||
      endTimes.some(
        (t, i) =>
          typeof t !== 'bigint' ||
          t < intervals[i] ||
          (i && (t <= endTimes[i - 1] || t - intervals[i] < endTimes[i - 1]))
      ))
  )
    throw Error('Invalid interval endpoints');
  const ordered = [...intervals].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
  const count = ordered.length;
  const total = ordered.reduce((a, b) => a + b, 0n);
  const percentile = (p) => Number(ordered[Math.ceil((count * p) / 100) - 1]) / 1e6;
  const slowCount = Math.ceil(count / 100);
  const slowTotal = ordered.slice(-slowCount).reduce((a, b) => a + b, 0n);
  const thresholds = [2777778n, 8333333n, 16666667n, 33333333n];
  return {
    count,
    render_span_ns: total.toString(),
    enclosing_span_ns: endTimes
      ? (endTimes.at(-1) - (endTimes[0] - intervals[0])).toString()
      : null,
    total_ns: total.toString(),
    mean_fps: (count * 1e9) / Number(total),
    p50_ms: percentile(50),
    p95_ms: percentile(95),
    p99_ms: percentile(99),
    max_ms: Number(ordered.at(-1)) / 1e6,
    low_1_percent_fps: (slowCount * 1e9) / Number(slowTotal),
    low_1_percent_count: slowCount,
    thresholds: thresholds.map((t) => {
      const selected = intervals.filter((n) => n > t),
        groups = [];
      let current = null;
      for (let i = 0; i < intervals.length; ++i) {
        const discontinuity = endTimes && i > 0 && endTimes[i] - intervals[i] !== endTimes[i - 1];
        if (intervals[i] <= t || discontinuity) current = null;
        if (intervals[i] <= t) continue;
        if (!current) {
          current = { count: 0, duration: 0n };
          groups.push(current);
        }
        current.count++;
        current.duration += intervals[i];
      }
      const groupedDuration = groups.reduce((n, g) => n + g.duration, 0n);
      const maxDuration = groups.reduce((n, g) => (g.duration > n ? g.duration : n), 0n);
      return {
        threshold_ns: t.toString(),
        count: selected.length,
        fraction: selected.length / count,
        duration_ns: selected.reduce((a, b) => a + b, 0n).toString(),
        consecutive_groups: {
          count: groups.length,
          duration_ns: groupedDuration.toString(),
          max_count: groups.reduce((n, g) => Math.max(n, g.count), 0),
          max_duration_ns: maxDuration.toString(),
        },
      };
    }),
    definition:
      'successful present-return intervals; nearest-rank percentiles; 1% low = reciprocal mean of slowest ceil(N/100) frames',
  };
}

if (process.argv.includes('--selftest')) {
  const a = statistics([1000000n, 2000000n, 3000000n, 4000000n]);
  assert.equal(a.p50_ms, 2);
  assert.equal(a.p99_ms, 4);
  assert.equal(a.mean_fps, 400);
  assert.equal(a.low_1_percent_fps, 250);
  assert.equal(a.thresholds[0].count, 2);
  const b = statistics([...Array(99).fill(1000000n), 100000000n]);
  assert.equal(b.p99_ms, 1);
  assert.equal(b.max_ms, 100);
  assert.equal(b.low_1_percent_fps, 10);
  assert.equal(statistics(Array(101).fill(1000000n)).low_1_percent_count, 2);
  assert.throws(() => statistics([]));
  assert.throws(() => statistics([0n]));
  assert.throws(() => statistics([1]));
  console.log('frame-statistics selftest passed');
}
