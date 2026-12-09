import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { statistics } from './frame-statistics.mjs';
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nfsmw-present-'));
const cli = new URL('./read-present.mjs', import.meta.url).pathname;
const marker = (seq, t, flow, loading, active) =>
  `PERF_ROUTE v=2 seq=${seq} steady_ns=${t} stamp=1 requested_profile=1 active_profile=1 flow=${flow} loading=${loading} race_valid=${active} phase=${active} mode=0 active=${active} timer=${active} collection_valid=1 collection=1234abcd event_valid=1 event=89abcdef`;
const routes = [
  marker(1, 500, 3, 0, 0),
  marker(2, 1500, 5, 1, 0),
  marker(3, 2500, 6, 0, 1),
  marker(4, 4500, 3, 0, 0),
  marker(5, 5500, 6, 0, 1),
];
const lines = [
  'PERF_PRESENT_START v=1 device=1 capacity=32',
  ...routes,
  'PERF_PRESENT_DUMP_BEGIN v=1 device=1 stored=8 dropped=0 successful=8 first_seq=1 last_seq=8 first_steady_ns=1000 last_steady_ns=8000',
  ...Array.from(
    { length: 8 },
    (_, i) =>
      `PERF_PRESENT v=1 device=1 seq=${i + 1} steady_ns=${(i + 1) * 1000} interval_valid=${i ? 1 : 0} interval_ns=${i ? 1000 : 0} wait_ns=0 acquire_ns=0 present_ns=0 result=0 context_valid=0`
  ),
  'PERF_PRESENT_DUMP_END v=1 device=1 rows=8 dump_ns=3 complete=1',
];
const good = lines.join('\n') + '\n';
let checks = 0;
function run(name, text = good, args = [], success = true) {
  const file = path.join(dir, name + '.log');
  fs.writeFileSync(file, text);
  const r = spawnSync(process.execPath, [cli, file, '1', '--race-segments', ...args], {
    encoding: 'utf8',
  });
  assert.equal(r.status === 0, success, `${name}: ${r.stderr}`);
  checks++;
  return success ? JSON.parse(r.stdout) : null;
}
const p = run('positive', good, ['--raw']);
assert.equal(p.whole_capture.count, 7);
assert.equal(p.whole_capture.raw_intervals.length, 7);
assert.deepEqual(
  p.state_spans.map((s) => s.kind),
  ['startup-or-menu', 'loading', 'timed-race', 'startup-or-menu', 'timed-race']
);
assert.deepEqual(
  p.race.segments.map((s) => [s.first_seq, s.last_seq]),
  [
    ['4', '4'],
    ['7', '8'],
  ]
);
assert.equal(p.race.segments.at(-1).censored, true);
assert.equal(p.full_timed_race.segments.at(-1).finished_race_proven, false);
const bounds = path.join(dir, 'bounds.json');
fs.writeFileSync(
  bounds,
  JSON.stringify({
    from_steady_ns: '2500',
    to_steady_ns: '7000',
    begin_label: 'observed HUD',
    end_label: 'natural exit observation',
  })
);
const bounded = run('bounds', good, ['--bounds', bounds, '--raw']);
assert.equal(bounded.whole_capture.count, 4);
assert.equal(bounded.whole_capture.raw_intervals[0].seq, '4');
assert.equal(bounded.whole_capture.raw_intervals.at(-1).seq, '7');
const tiny = run('no-whole-frame', good, ['2100', '2900']);
assert.equal(tiny.whole_capture.count, 0);
for (const [name, text] of [
  ['present-gap', good.replace('seq=4 steady_ns=4000', 'seq=5 steady_ns=4000')],
  [
    'interval-invalid',
    good.replace('steady_ns=4000 interval_valid=1', 'steady_ns=4000 interval_valid=0'),
  ],
  [
    'interval-mismatch',
    good.replace(
      'steady_ns=4000 interval_valid=1 interval_ns=1000',
      'steady_ns=4000 interval_valid=1 interval_ns=1001'
    ),
  ],
  [
    'first-interval',
    good.replace('interval_valid=0 interval_ns=0', 'interval_valid=1 interval_ns=0'),
  ],
  ['route-stamp-loss', good.replace('PERF_ROUTE v=2 seq=3', 'PERF_ROUTE v=2 seq=4')],
  ['missing-dump-terminal', lines.slice(0, -1).join('\n')],
  ['dropped', good.replace('dropped=0 successful=8', 'dropped=1 successful=9')],
  ['dump-endpoint', good.replace('last_steady_ns=8000', 'last_steady_ns=8001')],
  [
    'failed-present',
    good.replace(
      'seq=4 steady_ns=4000 interval_valid=1 interval_ns=1000 wait_ns=0 acquire_ns=0 present_ns=0 result=0',
      'seq=4 steady_ns=4000 interval_valid=1 interval_ns=1000 wait_ns=0 acquire_ns=0 present_ns=0 result=-4'
    ),
  ],
])
  run(name, text, [], false);
run('uncovered', good, ['900', '7000'], false);
fs.writeFileSync(
  bounds,
  JSON.stringify({ from_steady_ns: '2500', to_steady_ns: '7000', begin_label: 'HUD' })
);
run('missing-natural-end', good, ['--bounds', bounds], false);
const lostTail = run('undetectable-route-tail', good.replace(routes.at(-1) + '\n', ''));
assert.equal(lostTail.state_spans.at(-1).censored, true);
const v3extra =
  ' player_valid=1 player_index=0 player_handle=00000001 finished_valid=1 finished=0 knockout=0 totaled=0 engine_blown=0 busted_valid=1 busted=0 disqualified_valid=0 disqualified=0 input_pause_valid=1 input_paused=0 paused_valid=0 paused=0 stop_flags=0';
let v3 = good;
for (const r of routes) v3 = v3.replace(r, r.replace('v=2', 'v=3') + v3extra);
v3 = v3.replace(
  'PERF_ROUTE v=3 seq=4' + routes[3].split('seq=4')[1] + v3extra,
  'PERF_ROUTE v=3 seq=4' + routes[3].split('seq=4')[1] + v3extra.replace('finished=0', 'finished=1')
);
const terminal = run('natural-v3-terminal', v3);
assert.equal(terminal.full_timed_race.segments[0].completion_outcome, 'finished');
assert.equal(terminal.full_timed_race.segments[0].finished_race_proven, true);
const noTerminal = run(
  'natural-terminal-lost',
  v3
    .replace(v3.split('\n').find((l) => l.startsWith('PERF_ROUTE v=3 seq=4')) + '\n', '')
    .replace('PERF_ROUTE v=3 seq=5', 'PERF_ROUTE v=3 seq=4')
);
assert.equal(noTerminal.full_timed_race.segments[0].finished_race_proven, false);
const s = statistics([40000000n, 40000000n], [40000000n, 120000000n]);
assert.equal(s.thresholds[3].consecutive_groups.count, 2);
assert.equal(s.thresholds[3].consecutive_groups.duration_ns, '80000000');
const joined = statistics([40000000n, 40000000n], [40000000n, 80000000n]);
assert.equal(joined.thresholds[3].consecutive_groups.count, 1);
assert.equal(joined.thresholds[3].consecutive_groups.max_duration_ns, '80000000');
assert.equal(statistics([8333333n, 8333334n]).thresholds[1].count, 1);
assert.throws(
  () => statistics([40000000n, 40000000n], [40000000n, 60000000n]),
  /Invalid interval endpoints/
);
run('conflicting-bounds', good, ['2500', '7000', '--bounds', bounds], false);
fs.rmSync(dir, { recursive: true });
console.log(
  `PASS ${checks} CLI fixtures + disjoint/consecutive groups and strict threshold boundary`
);
