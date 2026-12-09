#!/usr/bin/env node
// Promoted from the verified external present-parser; see README.md.
import fs from 'node:fs';
import readline from 'node:readline';
import crypto from 'node:crypto';
import { statistics } from './frame-statistics.mjs';
import { pursuitIntervals } from './pursuit-intervals.mjs';

if (process.argv.includes('--help')) {
  console.log(
    'Usage: node tools/perf/read-present.mjs LOG DEVICE [FROM_NS TO_NS | --bounds MARKERS.json] [--race-segments] [--raw]\nSee tools/perf/README.md for metrics, native clock and integrity limits.'
  );
  process.exit(0);
}
const args = process.argv.slice(2),
  positional = [];
let raw = false,
  boundsFile = null;
let race = false,
  scenario = 'unclassified',
  heatFrom = null,
  heatTo = null,
  heatEvidence = null,
  pursuitMaxGap = null;
for (let i = 0; i < args.length; i++) {
  if (args[i] === '--raw') raw = true;
  else if (args[i] === '--bounds') {
    boundsFile = args[++i];
    if (!boundsFile) throw Error('Missing bounds file');
  } else if (args[i] === '--race-segments') race = true;
  else if (args[i] === '--scenario') scenario = args[++i];
  else if (args[i] === '--heat4-window') {
    heatFrom = BigInt(args[++i]);
    heatTo = BigInt(args[++i]);
  } else if (args[i] === '--heat4-evidence') heatEvidence = args[++i];
  else if (args[i] === '--pursuit-max-gap-ns') {
    pursuitMaxGap = BigInt(args[++i]);
    if (pursuitMaxGap <= 0n) throw Error('Pursuit max gap must be positive');
  } else if (args[i].startsWith('--')) throw Error(`Unknown option ${args[i]}`);
  else positional.push(args[i]);
}
if (!['ordinary', 'heat4', 'startup', 'unclassified'].includes(scenario))
  throw Error('Invalid external scenario label');
let heatProof = null;
if (heatFrom !== null || heatEvidence !== null || scenario === 'heat4') {
  if (
    !race ||
    heatFrom === null ||
    heatTo === null ||
    heatFrom < 0n ||
    heatTo <= heatFrom ||
    !heatEvidence
  )
    throw Error(
      'Heat4 requires --race-segments --heat4-window FROM TO --heat4-evidence FILE (explicit external confirmation)'
    );
  const evidence = fs.readFileSync(heatEvidence);
  if (!evidence.length || !fs.statSync(heatEvidence).isFile())
    throw Error('Heat4 evidence must be a nonempty regular file');
  heatProof = {
    path: heatEvidence,
    sha256: crypto.createHash('sha256').update(evidence).digest('hex'),
    source: 'explicit external heat4 confirmation; not inferred from PERF_ROUTE',
  };
}
let [file, deviceText, fromText, toText] = positional;
let boundsEvidence = null;
if (boundsFile) {
  if (fromText || toText) throw Error('Use either positional bounds or --bounds');
  boundsEvidence = JSON.parse(fs.readFileSync(boundsFile, 'utf8'));
  for (const k of ['from_steady_ns', 'to_steady_ns'])
    if (typeof boundsEvidence[k] !== 'string' || !/^\d+$/.test(boundsEvidence[k]))
      throw Error('Bounds require decimal nanosecond strings');
  for (const k of ['begin_label', 'end_label'])
    if (typeof boundsEvidence[k] !== 'string' || !boundsEvidence[k].trim())
      throw Error('Bounds require natural marker labels');
  if (positional.length > 2) throw Error('Do not mix positional bounds and --bounds');
  fromText = boundsEvidence.from_steady_ns;
  toText = boundsEvidence.to_steady_ns;
}
if (!file || !deviceText || Boolean(fromText) !== Boolean(toText) || positional.length > 4)
  throw Error(
    'usage: node read-present.mjs log device [from_ns to_ns] [--race-segments] [--scenario ordinary|startup|unclassified] [--pursuit-max-gap-ns NS] [--heat4-window FROM TO --heat4-evidence FILE]'
  );
const device = BigInt(deviceText),
  from = fromText ? BigInt(fromText) : 0n,
  to = toText ? BigInt(toText) : null;
if (from < 0n || (to !== null && to <= from)) throw Error('Invalid bounds');
if (pursuitMaxGap !== null && (!race || pursuitMaxGap <= 0n))
  throw Error('Positive pursuit freshness limit requires --race-segments');
const integer = (row, name) => {
  if (!/^\d+$/.test(row[name] ?? '')) throw Error(`Invalid ${name}`);
  return BigInt(row[name]);
};
const fields = (text) =>
  Object.fromEntries([...text.matchAll(/\b(\w+)=([^\s]+)/g)].map((m) => [m[1], m[2]]));
let start = null,
  begin = null,
  end = null,
  prior = null,
  rows = 0,
  worst = null,
  firstSteady = null;
const selected = [],
  samples = [],
  routes = [],
  pursuitEvents = [];
let pursuitPending = 0,
  pursuitDumps = 0;
let invalid = 0,
  unknown = 0,
  wait = 0n,
  acquire = 0n,
  present = 0n;
for await (const line of readline.createInterface({
  input: fs.createReadStream(file),
  crlfDelay: Infinity,
})) {
  const pursuit = line.match(/\bPERF_PURSUIT\s+(.*)/);
  if (pursuit && race) {
    if (pursuitDumps) throw Error('Pursuit event after final dump');
    pursuitEvents.push(fields(pursuit[1]));
    pursuitPending++;
    continue;
  }
  const pursuitDump = line.match(/\bPERF_PURSUIT_DUMP\s+(.*)/);
  if (pursuitDump && race) {
    const d = fields(pursuitDump[1]);
    if (
      pursuitDumps ||
      d.v !== '1' ||
      d.complete !== '1' ||
      integer(d, 'events') !== BigInt(pursuitPending) ||
      integer(d, 'events') > integer(d, 'capacity') ||
      ['dropped', 'lost_owners', 'clock_failures'].some((k) => integer(d, k) !== 0n)
    )
      throw Error('Incomplete/lossy PERF_PURSUIT dump');
    pursuitPending = 0;
    pursuitDumps++;
    continue;
  }
  const route = line.match(/\bPERF_ROUTE\s+(.*)/);
  if (route && race) {
    const r = fields(route[1]);
    if (!['1', '2', '3'].includes(r.v)) throw Error('Unsupported PERF_ROUTE version');
    if (routes.length && r.v !== routes[0].state.v) throw Error('Mixed PERF_ROUTE versions');
    if (r.v === '2' || r.v === '3') {
      if (integer(r, 'seq') !== BigInt(routes.length + 1))
        throw Error('PERF_ROUTE sequence gap/duplicate');
      for (const key of ['collection', 'event']) {
        if (!['0', '1'].includes(r[`${key}_valid`]) || !/^[a-fA-F0-9]{8}$/.test(r[key] ?? ''))
          throw Error(`Invalid route ${key} identity`);
      }
    }
    if (r.v === '3') {
      for (const key of [
        'player_valid',
        'finished_valid',
        'finished',
        'knockout',
        'totaled',
        'engine_blown',
        'busted_valid',
        'busted',
        'disqualified_valid',
        'disqualified',
        'input_pause_valid',
        'input_paused',
        'paused_valid',
        'paused',
      ])
        if (!['0', '1'].includes(r[key])) throw Error('Invalid v3 boolean ' + key);
      if (
        !/^[a-fA-F0-9]{8}$/.test(r.player_handle ?? '') ||
        !/^[a-fA-F0-9]$/.test(r.stop_flags ?? '')
      )
        throw Error('Invalid v3 player/stop identity');
      integer(r, 'player_index');
      if (r.finished_valid !== r.player_valid || r.busted_valid !== r.player_valid)
        throw Error('Inconsistent v3 local-player validity');
      const stop = parseInt(r.stop_flags, 16);
      if (
        ['knockout', 'totaled', 'engine_blown', 'busted'].some(
          (k, i) => Number(r[k]) !== ((stop >> i) & 1)
        )
      )
        throw Error('Inconsistent v3 raw stop fields');
      if (r.player_valid === '1' && parseInt(r.player_handle, 16) === 0)
        throw Error('Invalid v3 null player handle');
      if (r.disqualified_valid !== '0' || r.paused_valid !== '0')
        throw Error('Unsupported v3 disqualification/full-pause proof');
    }
    for (const key of [
      'steady_ns',
      'stamp',
      'requested_profile',
      'active_profile',
      'flow',
      'loading',
      'race_valid',
      'phase',
      'active',
      'timer',
    ])
      integer(r, key);
    if (!/^-?\d+$/.test(r.mode ?? '')) throw Error('Invalid route mode');
    if (!['0', '1'].includes(r.loading) || !['0', '1'].includes(r.race_valid))
      throw Error('Invalid route validity');
    const steady = integer(r, 'steady_ns');
    if (routes.length && steady <= routes.at(-1).steady)
      throw Error('Nonmonotonic/duplicate route boundary');
    routes.push({ steady, state: r });
    continue;
  }
  const match = line.match(/\b(PERF_PRESENT(?:_START|_DUMP_BEGIN|_DUMP_END)?)\s+(.*)/);
  if (!match) continue;
  const row = fields(match[2]);
  if (integer(row, 'device') !== device) continue;
  if (row.v !== '1') throw Error('Unsupported version');
  if (match[1] === 'PERF_PRESENT_START') {
    if (start) throw Error('Duplicate start');
    start = row;
    continue;
  }
  if (match[1] === 'PERF_PRESENT_DUMP_BEGIN') {
    if (!start || begin) throw Error('Invalid begin');
    begin = row;
    continue;
  }
  if (match[1] === 'PERF_PRESENT_DUMP_END') {
    if (!begin || end) throw Error('Invalid end');
    end = row;
    continue;
  }
  if (!begin || end) throw Error('Sample outside dump');
  const seq = integer(row, 'seq'),
    steady = integer(row, 'steady_ns'),
    interval = integer(row, 'interval_ns');
  if (seq !== BigInt(++rows)) throw Error('Sequence gap/duplicate');
  if (!['0', '1000001003'].includes(row.result)) throw Error('Unsuccessful present sample');
  if (!['0', '1'].includes(row.interval_valid) || !['0', '1'].includes(row.context_valid))
    throw Error('Invalid validity');
  if (prior !== null) {
    if (row.interval_valid !== '1' || steady <= prior || steady - prior !== interval)
      throw Error('Broken interval boundary');
  } else {
    if (row.interval_valid !== '0' || interval !== 0n)
      throw Error('First interval must be invalid');
    firstSteady = steady;
  }
  if (row.interval_valid === '1' && steady - interval >= from && (to === null || steady <= to)) {
    selected.push(interval);
    samples.push({ row, steady, begin: steady - interval, interval });
    if (row.context_valid === '0') ++unknown;
    if (!worst || interval > BigInt(worst.interval_ns)) worst = row;
    wait += integer(row, 'wait_ns');
    acquire += integer(row, 'acquire_ns');
    present += integer(row, 'present_ns');
  } else ++invalid;
  prior = steady;
}
if (
  !start ||
  !begin ||
  !end ||
  end.complete !== '1' ||
  integer(begin, 'stored') !== BigInt(rows) ||
  integer(end, 'rows') !== BigInt(rows)
)
  throw Error('Missing/incomplete dump');
if (BigInt(rows) > integer(start, 'capacity')) throw Error('Capacity exceeded');
if (integer(begin, 'successful') !== BigInt(rows) + integer(begin, 'dropped'))
  throw Error('Overflow accounting mismatch');
if (integer(begin, 'dropped') !== 0n) throw Error('Overflowed capture; choose a shorter run');
if (
  rows < 1 ||
  integer(begin, 'first_seq') !== 1n ||
  integer(begin, 'last_seq') !== BigInt(rows) ||
  integer(begin, 'first_steady_ns') !== firstSteady ||
  integer(begin, 'last_steady_ns') !== prior
)
  throw Error('Dump endpoints differ from actual samples');
if (fromText && (from < firstSteady || to > prior))
  throw Error('Requested bounds not covered by complete capture');
if (pursuitPending) throw Error('Missing PERF_PURSUIT dump completion');
if (pursuitMaxGap !== null && pursuitDumps !== 1)
  throw Error('Automatic pursuit extraction requires one complete PERF_PURSUIT dump');
const output = {
  file,
  device: device.toString(),
  from_steady_ns: from.toString(),
  to_steady_ns: to?.toString() ?? null,
  stored: rows,
  excluded: invalid,
  unknown_context: unknown,
  bounds_evidence: boundsEvidence,
  ...(raw
    ? {
        raw_intervals: samples.map((s) => ({
          ...s.row,
          begin_steady_ns: s.begin.toString(),
          end_steady_ns: s.steady.toString(),
        })),
      }
    : {}),
  timing_totals_ns: {
    wait: wait.toString(),
    acquire: acquire.toString(),
    present: present.toString(),
  },
  dump_ns: integer(end, 'dump_ns').toString(),
  worst,
  ...(selected.length
    ? statistics(
        selected,
        samples.map((s) => s.steady)
      )
    : { count: 0 }),
};
if (race) {
  if (!routes.length) throw Error('No PERF_ROUTE boundaries; cannot identify race intervals');
  // EnterRace publishes phase=1; ResetForFreeRoam phase=0. Require active
  // timing and matching profile banks; never infer racing from flow=6 alone.
  const terminal = (r) =>
    r.v === '3' &&
    ((r.finished_valid === '1' && r.finished === '1') ||
      (r.busted_valid === '1' && r.busted === '1'));
  const isRace = (r) =>
    !terminal(r) &&
    r.flow === '6' &&
    r.loading === '0' &&
    r.race_valid === '1' &&
    r.phase === '1' &&
    r.active === '1' &&
    r.timer === '1' &&
    r.requested_profile === r.active_profile;
  const automatic = pursuitIntervals(pursuitEvents, pursuitMaxGap, prior);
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
  const intervalSlice = (a, b) => {
    const first = lower(samples, (s) => s.begin >= a),
      last = lower(samples, (s) => s.steady > b);
    return samples.slice(first, Math.max(first, last));
  };
  const covering = (array, a, b) => {
    const i = lower(array, (h) => h.end > a),
      h = array[i];
    return h && h.begin <= a && h.end >= b ? h : null;
  };
  const heatBounds = [
    ...new Set(
      [
        heatFrom,
        heatTo,
        ...automatic.intervals.flatMap((h) => [h.begin, h.end]),
        ...automatic.potential.flatMap((h) => [h.begin, h.end]),
      ].filter((t) => t !== null)
    ),
  ].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
  const segments = [],
    pursuitSegments = [],
    fullSegments = [];
  // This view measures the selected race's actual workload, including police.
  // A non-timed/loading/profile/identity edge ends an attempt, including restart.
  const identityKey = (r) =>
    JSON.stringify([
      r.requested_profile,
      r.active_profile,
      r.collection_valid,
      r.collection,
      r.event_valid,
      r.event,
      r.mode,
    ]);
  for (let i = 0; i < routes.length;) {
    if (!isRace(routes[i].state)) {
      i++;
      continue;
    }
    const first = i,
      key = identityKey(routes[i].state);
    let last = i;
    while (
      last + 1 < routes.length &&
      isRace(routes[last + 1].state) &&
      identityKey(routes[last + 1].state) === key
    )
      last++;
    const a = routes[first].steady,
      b = last + 1 < routes.length ? routes[last + 1].steady : prior,
      intervals = intervalSlice(a, b);
    if (intervals.length) {
      const overlaps = intervals.filter(
        (x) =>
          (heatFrom !== null && x.begin >= heatFrom && x.steady <= heatTo) ||
          covering(automatic.intervals, x.begin, x.steady)
      );
      const possible = intervals.filter((x) => covering(automatic.potential, x.begin, x.steady));
      const next = routes[last + 1]?.state;
      const matchingTerminal =
        next &&
        terminal(next) &&
        identityKey(next) === key &&
        routes[first].state.player_valid === '1' &&
        next.player_handle === routes[first].state.player_handle &&
        routes
          .slice(first, last + 1)
          .every(
            (r) => r.state.player_valid === '1' && r.state.player_handle === next.player_handle
          );
      const outcome = matchingTerminal
        ? next.finished === '1' && next.busted === '1'
          ? 'finished-and-busted'
          : next.finished === '1'
            ? 'finished'
            : 'busted'
        : 'unknown';
      const censored =
        last + 1 === routes.length || first === 0 || from > a || (to !== null && to < b);
      fullSegments.push({
        kind: 'full-timed-race',
        state: routes[first].state,
        first_route_index: first,
        last_route_index: last,
        first_route_seq: routes[first].state.seq ?? null,
        last_route_seq: routes[last].state.seq ?? null,
        boundary_begin_ns: a.toString(),
        boundary_end_ns: b.toString(),
        interval_begin_ns: intervals[0].begin.toString(),
        interval_end_ns: intervals.at(-1).steady.toString(),
        first_seq: intervals[0].row.seq,
        last_seq: intervals.at(-1).row.seq,
        censored,
        complete_race_eligible: !censored,
        completion_outcome: outcome,
        outcome_evidence: matchingTerminal
          ? {
              route_seq: next.seq,
              steady_ns: routes[last + 1].steady.toString(),
              player_handle: next.player_handle,
              finished_valid: next.finished_valid,
              finished: next.finished,
              busted_valid: next.busted_valid,
              busted: next.busted,
            }
          : null,
        finished_race_proven: !censored && matchingTerminal && next.finished === '1',
        in_race_pursuit: {
          confirmed_interval_count: overlaps.length,
          possible_interval_count: possible.length,
          heavy_free_roam: false,
        },
        unknown_context: intervals.filter((x) => x.row.context_valid === '0').length,
        ...statistics(
          intervals.map((x) => x.interval),
          intervals.map((x) => x.steady)
        ),
      });
    }
    i = last + 1;
  }
  let uncertainPursuitIntervals = 0;
  for (let i = 0; i < routes.length; i++) {
    const route = routes[i];
    const finish = i + 1 < routes.length ? routes[i + 1].steady : prior;
    const cuts = [
      route.steady,
      ...heatBounds.slice(
        lower(heatBounds, (t) => t > route.steady),
        lower(heatBounds, (t) => t >= finish)
      ),
      finish,
    ];
    for (let j = 0; j < cuts.length - 1; j++) {
      const spanBegin = cuts[j],
        spanEnd = cuts[j + 1];
      const manualHeat = heatFrom !== null && spanBegin >= heatFrom && spanEnd <= heatTo;
      const observedHeat = covering(automatic.intervals, spanBegin, spanEnd);
      const heat = manualHeat || Boolean(observedHeat);
      if (!heat && covering(automatic.potential, spanBegin, spanEnd)) {
        uncertainPursuitIntervals += intervalSlice(spanBegin, spanEnd).length;
        continue;
      }
      const state = route.state;
      const pursuit =
        heat &&
        state.flow === '6' &&
        state.loading === '0' &&
        state.requested_profile === state.active_profile;
      // Externally confirmed pursuit windows are never pooled into normal racing.
      if (heat ? !pursuit : !isRace(state)) continue;
      const intervals = intervalSlice(spanBegin, spanEnd);
      // Even equivalent marker changes remain separate; no concatenation across
      // pauses, loading, restart/profile changes or other state transitions.
      if (!intervals.length) continue;
      const censored =
        i + 1 === routes.length ||
        spanBegin !== route.steady ||
        spanEnd !== finish ||
        from > spanBegin ||
        (to !== null && to < spanEnd);
      const destination = pursuit ? pursuitSegments : segments;
      destination.push({
        route_index: i,
        state,
        kind: pursuit ? 'pursuit' : 'race',
        scenario_label: pursuit ? 'heat4' : scenario === 'heat4' ? 'unclassified' : scenario,
        ...(pursuit
          ? {
              scope:
                state.race_valid === '1' && state.phase === '1'
                  ? 'in-race pursuit'
                  : state.race_valid === '0' && state.phase === '0'
                    ? 'free-roam pursuit'
                    : 'unclassified pursuit',
              heavy_free_roam_eligible: state.race_valid === '0' && state.phase === '0',
              heat_evidence: {
                manual: manualHeat ? heatProof : null,
                automatic: observedHeat
                  ? {
                      ...observedHeat,
                      begin: observedHeat.begin.toString(),
                      end: observedHeat.end.toString(),
                    }
                  : null,
              },
              heavy_scenario_confirmed: false,
              helicopter: 'unknown',
              traffic: 'unknown',
              track: 'unknown',
            }
          : {}),
        identity:
          state.v !== '1'
            ? {
                collection: state.collection_valid === '1' ? state.collection : null,
                event: state.event_valid === '1' ? state.event : null,
              }
            : null,
        boundary_begin_ns: spanBegin.toString(),
        boundary_end_ns: spanEnd.toString(),
        end_reason:
          spanEnd !== finish
            ? 'external-window-boundary'
            : i + 1 < routes.length
              ? 'state-transition'
              : 'capture-end',
        censored,
        complete_race_eligible:
          !pursuit &&
          !censored &&
          (i === 0 ? false : !isRace(routes[i - 1].state)) &&
          !isRace(routes[i + 1].state),
        first_seq: intervals[0].row.seq,
        last_seq: intervals.at(-1).row.seq,
        interval_begin_ns: intervals[0].begin.toString(),
        interval_end_ns: intervals.at(-1).steady.toString(),
        unknown_context: intervals.filter((s) => s.row.context_valid === '0').length,
        ...statistics(
          intervals.map((s) => s.interval),
          intervals.map((s) => s.steady)
        ),
      });
    }
  }
  // Keep every native state span distinct, including equal-state markers.
  output.state_spans = routes.map((r, i) => {
    const finish = routes[i + 1]?.steady ?? prior,
      intervals = intervalSlice(r.steady, finish);
    const state = r.state;
    const kind =
      state.loading === '1'
        ? 'loading'
        : isRace(state)
          ? 'timed-race'
          : state.flow === '6'
            ? 'non-timed-gameplay-or-transition'
            : 'startup-or-menu';
    return {
      kind,
      state,
      boundary_begin_ns: r.steady.toString(),
      boundary_end_ns: finish.toString(),
      censored: i + 1 === routes.length || from > r.steady || (to !== null && to < finish),
      first_seq: intervals[0]?.row.seq ?? null,
      last_seq: intervals.at(-1)?.row.seq ?? null,
      ...(intervals.length
        ? statistics(
            intervals.map((s) => s.interval),
            intervals.map((s) => s.steady)
          )
        : { count: 0 }),
    };
  });
  output.race = {
    route_markers: routes.length,
    segments,
    interval_count: segments.reduce((n, s) => n + s.count, 0),
    scenario_label: scenario === 'heat4' ? 'unclassified' : scenario,
    label_source: 'external CLI label; neither route schema observes heat/pursuit',
    route_integrity:
      routes[0].state.v !== '1'
        ? 'v2/v3 contiguous seq=1..N and monotonic timestamps checked; missing tail remains possible'
        : 'v1 timestamps checked; no route sequence/count, so silent loss of an entire state marker is not detectable',
    combined_statistics: null,
    boundary_policy:
      'whole successful present-return intervals contained in one route-state span; intervals crossing a transition excluded; no interpolation or game-stamp duration',
    limitation:
      'State spans are not proof of a whole race; open tails are censored. No cross-segment aggregation. Heat4 requires manual proof+bounds or fresh passive observations; uncertain heat spans excluded.',
  };
  output.full_timed_race = {
    segments: fullSegments,
    interval_count: fullSegments.reduce((n, s) => n + s.count, 0),
    policy:
      'all timed race intervals including confirmed/possible pursuit; restart/loading/non-timed/identity/profile transitions end an attempt; independent of pure nonpursuit slice',
    pause_policy:
      'no unsupported pause inference; input_pause is not proof of full simulation pause',
    combined_statistics: null,
  };
  output.non_pursuit_race = output.race;
  output.pursuit = {
    scenario: 'heat4',
    evidence: heatProof,
    window_begin_ns: heatFrom?.toString() ?? null,
    window_end_ns: heatTo?.toString() ?? null,
    heat4_confirmed: pursuitSegments.length > 0,
    heavy_scenario_confirmed: false,
    segments: pursuitSegments,
    interval_count: pursuitSegments.reduce((n, s) => n + s.count, 0),
    combined_statistics: null,
    excluded_uncertain_intervals: uncertainPursuitIntervals,
    automatic: {
      ...automatic,
      dumps: pursuitDumps,
      observation_bounded: true,
      continuous_heat_proven: false,
      freshness_policy:
        'explicit max gap; not proof of scheduler frequency or constant state between observations',
      player_scope: 'playerPursuit classification; no local-player index proof',
      ...(pursuitDumps
        ? {}
        : {
            status: 'legacy/uninstrumented capture: missing pursuit dump is not proof of absence',
          }),
      potential: automatic.potential.map((h) => ({
        begin: h.begin.toString(),
        end: h.end.toString(),
      })),
      intervals: automatic.intervals.map((h) => ({
        ...h,
        begin: h.begin.toString(),
        end: h.end.toString(),
      })),
    },
  };
  delete output.worst;
  // Overall statistics describe startup/loading/menu too; with --race-segments
  // keep them under an explicit heading, never present them as race results.
  const {
    race: raceResult,
    non_pursuit_race,
    full_timed_race,
    pursuit,
    state_spans,
    ...wholeCapture
  } = output;
  console.log(
    JSON.stringify(
      {
        whole_capture: wholeCapture,
        state_spans,
        race: raceResult,
        non_pursuit_race,
        full_timed_race,
        pursuit,
      },
      null,
      2
    )
  );
} else console.log(JSON.stringify(output, null, 2));
