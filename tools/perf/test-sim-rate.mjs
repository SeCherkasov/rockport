import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {parseSample,analyze} from './sim-rate.mjs';
const row=(ns,tick,extra={})=>'PERF_SIM_TICKS '+Object.entries({v:1,stamp:tick,steady_ns:ns,route_seq:1,valid:1,owner:'0x1234',tick,step_bits:'3b360b61',...extra}).map(([k,v])=>`${k}=${v}`).join(' ');
const rows=[row(100,1),row(200,37),row(300,73),row(400,109)];
const parse=rs=>rs.map((s,i)=>parseSample(s,i+1));
const rate=rs=>analyze(parse(rs),150n,450n,200n);
let n=0;
assert.equal(parseSample(row(100,1,{owner:"00001234"}),1).owner,"0x1234");n++;
const good=rate(rows);assert.equal(good.qualified,true);assert.equal(good.segments[0].delta_tick,'72');assert.equal(good.segments[0].achieved_hz,360000000);assert.equal(good.coverage.leading_unmeasured_ns,'50');assert.equal(good.coverage.trailing_unmeasured_ns,'50');n++;
const hz360=analyze(parse([row(1000000000,10),row(2000000000,370)]),1000000000n,2000000000n,1000000000n);
assert.equal(hz360.qualified,true);assert.equal(hz360.segments[0].achieved_hz,360);n++;
assert.equal(analyze(parse(rows),200n,2000n,200n).qualified,false);n++;
for(const [name,extra] of [['owner',{owner:'0x5678'}],['route',{route_seq:2}],['reset',{tick:0}],['step',{step_bits:'3c888889'}],['null',{valid:0,owner:'(nil)',tick:0,step_bits:'00000000'}]]) {
  const result=rate([rows[0],rows[1],row(300,73,extra),rows[3]]);
  assert.equal(result.qualified,false,name);assert.ok(result.issues.length,name);n++;
}
assert.equal(analyze(parse(rows),100n,400n,50n).qualified,false);n++;
assert.equal(analyze([],100n,400n,200n).qualified,false);n++;
assert.equal(analyze(parse(rows),200n,2000n,200n).coverage.trailing_unmeasured_ns,'1600');n++;
assert.throws(()=>rate([rows[1],rows[0]]),/Nonmonotonic/);n++;
for(const s of [row(200,3,{v:2}),rows[0]+' tick=5',row(200,3,{step_bits:'7fc00000'}),row(200,3,{owner:'0x0'}),row(200,3,{tick:'4294967296'}),row(200,3,{steady_ns:'1e3'}),rows[0].replace(' tick=1','')]) {assert.throws(()=>parseSample(s,1));n++;}
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'sim-rate-'));
try {
 const log=path.join(dir,'log');fs.writeFileSync(log,rows.join('\n'));
 const cli=(more)=>spawnSync(process.execPath,[new URL('./sim-rate.mjs',import.meta.url).pathname,log,...more],{encoding:'utf8'});
 let p=cli(['150','450','--max-gap-ns','200']);assert.equal(p.status,0,p.stderr);assert.equal(JSON.parse(p.stdout).qualified,true);n++;
 p=cli(['150','450','--max-gap-ns','50']);assert.equal(p.status,2);assert.equal(JSON.parse(p.stdout).qualified,false);n++;
 p=cli(['450','150','--max-gap-ns','200']);assert.equal(p.status,1);assert.equal(p.stdout,'');n++;
} finally {fs.rmSync(dir,{recursive:true});}
console.log(`PASS ${n} sim-rate positive/negative contracts`);
