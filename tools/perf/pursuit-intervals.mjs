// Passive PERF_PURSUIT v1 qualification. No interpolation beyond consecutive
// admitted observations; no assertion about traffic, helicopters or the track.
export function pursuitIntervals(events, maxGap, captureEnd) {
  const byId = new Map(),
    retired = new Set();
  let previousTime = null,
    barrier = null,
    stale = 0,
    ambiguous = 0;
  const uint = (r, k) => {
    if (!/^\d+$/.test(r[k] ?? '')) throw Error(`Invalid pursuit ${k}`);
    return BigInt(r[k]);
  };
  for (let i = 0; i < events.length; i++) {
    const r = events[i];
    if (r.v !== '1' || uint(r, 'seq') !== BigInt(i + 1))
      throw Error('PERF_PURSUIT version/sequence gap');
    const time = uint(r, 'steady_ns'),
      id = uint(r, 'id');
    uint(r, 'stamp');
    uint(r, 'reason');
    if (previousTime !== null && time < previousTime) throw Error('Nonmonotonic pursuit timestamp');
    previousTime = time;
    if (
      !['observe', 'invalid', 'end'].includes(r.event) ||
      !['0', '1'].includes(r.player) ||
      !['0', '1'].includes(r.target_active) ||
      !['0', '1'].includes(r.heat_valid) ||
      !/^[-+]?\d+$/.test(r.heat ?? '')
    )
      throw Error('Invalid pursuit state');
    if (!['task', 'inactive', 'lifetime', 'capacity', 'clock'].includes(r.source))
      throw Error('Invalid pursuit source');
    if (id === 0n) {
      if (r.event !== 'invalid') throw Error('Pursuit id zero requires invalid barrier');
      if (barrier === null) barrier = time;
      continue;
    }
    if (retired.has(r.id)) throw Error('Reused ended pursuit lifetime');
    if (
      r.event === 'observe' &&
      (r.player !== '1' ||
        r.target_active !== '1' ||
        r.heat_valid !== '1' ||
        r.reason !== '0' ||
        r.source !== 'task')
    )
      throw Error('Unadmitted pursuit observation');
    let list = byId.get(r.id);
    if (!list) byId.set(r.id, (list = []));
    list.push({ ...r, time });
    if (r.event === 'end') retired.add(r.id);
  }
  const candidates = [],
    occupancy = [],
    potential = [];
  for (const [id, list] of byId)
    for (let i = 0; i < list.length; i++) {
      const a = list[i],
        b = list[i + 1],
        finish = b?.time ?? captureEnd;
      if (a.event === 'observe' && a.heat === '4' && finish > a.time)
        potential.push({ begin: a.time, end: finish });
      // Non-task invalid metadata does not prove this lifetime is a nonplayer.
      if (
        a.event !== 'end' &&
        (a.player === '1' || (a.event === 'invalid' && a.source !== 'task')) &&
        finish > a.time
      )
        occupancy.push({ id, begin: a.time, end: finish });
      if (
        !b ||
        a.event !== 'observe' ||
        b.event !== 'observe' ||
        a.heat !== '4' ||
        b.heat !== '4' ||
        b.time <= a.time
      )
        continue;
      if (maxGap === null) continue;
      if (b.time - a.time > maxGap) {
        stale++;
        continue;
      }
      if (barrier !== null && b.time > barrier) continue;
      candidates.push({
        id,
        begin: a.time,
        end: b.time,
        first_observation_seq: a.seq,
        last_observation_seq: b.seq,
        evidence_source: 'PERF_PURSUIT v1 consecutive fresh admitted task observations',
        max_gap_ns: maxGap.toString(),
      });
    }
  // Sweep lifetime occupancy once. All observations of one lifetime count as
  // one occupant, including when its adjacent intervals meet at a timestamp.
  const endpoints = occupancy.flatMap((o) => [
    { time: o.begin, id: o.id, delta: 1 },
    { time: o.end, id: o.id, delta: -1 },
  ]);
  endpoints.sort((a, b) => (a.time < b.time ? -1 : a.time > b.time ? 1 : 0));
  const active = new Map(),
    unique = [];
  for (let i = 0; i < endpoints.length;) {
    const time = endpoints[i].time;
    while (i < endpoints.length && endpoints[i].time === time) {
      const e = endpoints[i++],
        count = (active.get(e.id) ?? 0) + e.delta;
      if (count) active.set(e.id, count);
      else active.delete(e.id);
    }
    if (i < endpoints.length && active.size === 1)
      unique.push({ id: active.keys().next().value, begin: time, end: endpoints[i].time });
  }
  const lower = (array, predicate) => {
    let a = 0,
      b = array.length;
    while (a < b) {
      const m = (a + b) >>> 1;
      if (predicate(array[m])) b = m;
      else a = m + 1;
    }
    return a;
  };
  // Candidates intersect disjoint unique spans by binary search, rather than
  // scanning every occupancy for each repeated task observation.
  const intervals = [];
  for (const c of candidates) {
    let admitted = 0n;
    for (
      let i = lower(unique, (u) => u.end > c.begin);
      i < unique.length && unique[i].begin < c.end;
      i++
    ) {
      const u = unique[i];
      if (u.id !== c.id) continue;
      const begin = u.begin > c.begin ? u.begin : c.begin,
        end = u.end < c.end ? u.end : c.end;
      if (end > begin) {
        intervals.push({ ...c, begin, end });
        admitted += end - begin;
      }
    }
    if (admitted < c.end - c.begin) ambiguous++;
  }
  intervals.sort((a, b) => (a.begin < b.begin ? -1 : a.begin > b.begin ? 1 : 0));
  const merged = [];
  for (const interval of intervals) {
    const last = merged.at(-1);
    if (last && last.id === interval.id && last.end === interval.begin) {
      last.end = interval.end;
      last.last_observation_seq = interval.last_observation_seq;
    } else merged.push({ ...interval });
  }
  potential.sort((a, b) => (a.begin < b.begin ? -1 : a.begin > b.begin ? 1 : 0));
  const potentialUnion = [];
  for (const interval of potential) {
    const last = potentialUnion.at(-1);
    if (last && interval.begin <= last.end) {
      if (interval.end > last.end) last.end = interval.end;
    } else potentialUnion.push({ ...interval });
  }
  return {
    intervals: merged,
    potential: potentialUnion,
    observations: events.length,
    lifetimes: byId.size,
    stale_pairs: stale,
    ambiguous_spans: ambiguous,
    global_invalid_from_ns: barrier?.toString() ?? null,
    max_gap_ns: maxGap?.toString() ?? null,
    status:
      maxGap === null
        ? 'automatic qualification disabled: supply --pursuit-max-gap-ns'
        : events.length
          ? 'validated observed spans only'
          : 'no pursuit markers',
    heavy_scenario_confirmed: false,
    helicopter: 'unknown',
    traffic: 'unknown',
    track: 'unknown',
    tail_policy:
      'no extension past last admitted observation; end/invalid break heat spans; global invalid disables all later automatic evidence',
  };
}
