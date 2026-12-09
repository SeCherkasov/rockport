#!/usr/bin/env node
// PERF_SIM_TICKS only. Bounds must come from the same native steady clock.
import fs from 'node:fs';
import readline from 'node:readline';
import { pathToFileURL } from 'node:url';

const decimal = /^(0|[1-9][0-9]*)$/;
function uint(s, name, max) {
  if (!decimal.test(s ?? '')) throw Error(`Invalid ${name}`);
  const n = BigInt(s);
  if (max !== undefined && n > max) throw Error(`Out of range ${name}`);
  return n;
}
export function parseSample(line, number) {
  const at = line.indexOf('PERF_SIM_TICKS');
  if (at < 0) return null;
  const fields = {};
  for (const token of line.slice(at + 'PERF_SIM_TICKS'.length).trim().split(/\s+/)) {
    const pair = token.match(/^([a-z_]+)=(\S+)$/);
    if (!pair || Object.hasOwn(fields, pair[1])) throw Error(`Malformed sample at line ${number}`);
    fields[pair[1]] = pair[2];
  }
  const keys = ['v','stamp','steady_ns','route_seq','valid','owner','tick','step_bits'];
  if (Object.keys(fields).length !== keys.length || keys.some(k => !Object.hasOwn(fields,k)))
    throw Error(`Unexpected schema at line ${number}`);
  if (fields.v !== '1') throw Error(`Unsupported version at line ${number}`);
  const valid = uint(fields.valid,'valid',1n) === 1n;
  let owner;
  if (fields.owner === '(nil)') owner = 0n;
  else if (/^0x[0-9a-f]+$/i.test(fields.owner)) owner = BigInt(fields.owner);
  else if (/^(?:[0-9a-f]{8}|[0-9a-f]{16})$/i.test(fields.owner)) owner = BigInt(`0x${fields.owner}`);
  else throw Error(`Invalid owner at line ${number}`);
  if (!/^[0-9a-f]{8}$/i.test(fields.step_bits)) throw Error(`Invalid step_bits at line ${number}`);
  const step = Buffer.from(fields.step_bits,'hex').readFloatBE();
  const tick = uint(fields.tick,'tick',0xffffffffn);
  if ((valid && (owner === 0n || !Number.isFinite(step) || step <= 0)) ||
      (!valid && (owner !== 0n || tick !== 0n || fields.step_bits !== '00000000')))
    throw Error(`Inconsistent validity at line ${number}`);
  return {line:number, ns:uint(fields.steady_ns,'steady_ns'), stamp:uint(fields.stamp,'stamp',0xffffffffn),
    route:uint(fields.route_seq,'route_seq'), valid, owner:`0x${owner.toString(16)}`, tick,
    step_bits:fields.step_bits.toLowerCase(), step_seconds:step};
}
function endpoint(s) {
  return {line:s.line,steady_ns:String(s.ns),stamp:String(s.stamp),route_seq:String(s.route),
    owner:s.owner,tick:String(s.tick),step_bits:s.step_bits,step_seconds:s.step_seconds};
}
export function analyze(samples, begin, end, maxGap) {
  if (begin < 0n || end <= begin || maxGap <= 0n) throw Error('Invalid bounds or max gap');
  for (let i=1;i<samples.length;i++)
    if (samples[i].ns <= samples[i-1].ns) throw Error('Nonmonotonic or duplicate sample timestamp');
  const inside = samples.filter(s=>s.ns >= begin && s.ns <= end);
  const issues=[], runs=[];
  let run=[];
  const flush=()=>{if(run.length) runs.push(run); run=[];};
  for (const s of inside) {
    if (!s.valid) {issues.push({line:s.line,reason:'null_scheduler'});flush();continue;}
    const p=run.at(-1);
    if (p) {
      const reasons=[];
      if (s.owner !== p.owner) reasons.push('owner_changed');
      if (s.route !== p.route) reasons.push('route_changed');
      if (s.tick < p.tick) reasons.push('tick_decreased_reset_or_wrap');
      if (s.step_bits !== p.step_bits) reasons.push('step_changed');
      if (s.ns-p.ns > maxGap) reasons.push('sample_gap');
      if (reasons.length) {issues.push({line:s.line,previous_line:p.line,reasons,gap_ns:String(s.ns-p.ns)});flush();}
    }
    run.push(s);
  }
  flush();
  const segments=runs.map(r=>{
    const a=r[0],b=r.at(-1),duration=b.ns-a.ns,delta=b.tick-a.tick;
    return {samples:r.length,first:endpoint(a),last:endpoint(b),duration_ns:String(duration),
      delta_tick:String(delta),achieved_hz:duration>0n?Number(delta)*1e9/Number(duration):null,
      adjacent_gaps_ns:r.slice(1).map((s,i)=>String(s.ns-r[i].ns))};
  });
  const first=inside[0],last=inside.at(-1);
  if (!first || inside.length < 2) issues.push({reason:"insufficient_interior_samples"});
  if (first && (first.ns-begin > maxGap || end-last.ns > maxGap))
    issues.push({reason:"boundary_coverage_gap"});
  const qualified=issues.length===0 && segments.length===1 && segments[0].samples>=2;
  return {schema:'sim-rate-v1',qualified,rate_scope:'interior_endpoints_only',requested:{begin_steady_ns:String(begin),end_steady_ns:String(end),duration_ns:String(end-begin),max_gap_ns:String(maxGap)},
    input_samples:samples.length,interior_samples:inside.length,
    coverage:{first_steady_ns:first?String(first.ns):null,last_steady_ns:last?String(last.ns):null,
      leading_unmeasured_ns:first?String(first.ns-begin):String(end-begin),trailing_unmeasured_ns:last?String(end-last.ns):String(end-begin),
      measured_fraction:qualified?Number(BigInt(segments[0].duration_ns))/Number(end-begin):null},
    issues,segments,meaning:'Scheduler tick progress only between reported interior endpoints; no render FPS, observer-cost, loading or gameplay claim. Route changes are barriers. Reset/wrap is never inferred as progress; same-address destroy/recreate and resets hidden entirely between samples are not detectable.'};
}
async function main() {
  const args=process.argv.slice(2);
  if(args.length!==5 || args[3]!=='--max-gap-ns') throw Error('Usage: node tools/perf/sim-rate.mjs LOG BEGIN_STEADY_NS END_STEADY_NS --max-gap-ns N');
  const begin=uint(args[1],'begin'),end=uint(args[2],'end'),gap=uint(args[4],'max-gap');
  const samples=[];let number=0;
  for await(const line of readline.createInterface({input:fs.createReadStream(args[0]),crlfDelay:Infinity})) {
    const s=parseSample(line,++number);if(s)samples.push(s);
  }
  const result=analyze(samples,begin,end,gap);
  console.log(JSON.stringify(result,null,2));
  if(!result.qualified) process.exitCode=2;
}
if(process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href)
  main().catch(e=>{console.error(`sim-rate: ${e.message}`);process.exitCode=1;});
