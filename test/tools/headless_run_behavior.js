'use strict';
const fs = require('fs');
const path = require('path');
const cp = require('child_process');
const assert = require('assert');
const self = __filename;
const name = launcher => cp.execFileSync(launcher, ['--desktop-name'], {encoding:'utf8', windowsHide:true}).trim();
const mode = process.argv[2];
if (mode === 'args') {
  let input = '';
  process.stdin.setEncoding('utf8');
  process.stdin.on('data', chunk => input += chunk);
  process.stdin.on('end', () => { process.stdout.write(JSON.stringify({desktop:name(process.argv[3]), cwd: process.cwd(), args: process.argv.slice(4), input})); process.stderr.write('stderr-marker'); process.exit(77); });
} else if (mode === 'grandchild') {
  // Both observers use existence as readiness. Publish only after close.
  const marker = process.argv[3];
  const pending = marker + '.tmp';
  fs.writeFileSync(pending, String(process.pid), {flag: 'wx'});
  fs.renameSync(pending, marker);
  setInterval(() => {}, 1000);
} else if (mode === 'child') {
  const marker = process.argv[3];
  const child = cp.spawn(process.execPath, [self, 'grandchild', marker], {windowsHide:true,stdio: 'ignore'});
  child.unref();
  const timer = setInterval(() => {
    if (fs.existsSync(marker)) {
      if (process.argv[4] === 'exit') { clearInterval(timer); process.exit(0); }
    }
  }, 25);
  setTimeout(() => process.exit(4), 10000).unref();
} else {
  const launcher = process.env.NXVM_DESKTOP_LAUNCHER || require('../../tools/shared/desktop.js').desktop();
  const supervisor = path.resolve(process.argv[2]);
  const work = require('../../tools/shared/workspace.js').fixture('headless-run');
  const sleep = ms => new Promise(r => setTimeout(r, ms));
  const alive = pid => { try { process.kill(pid, 0); return true; } catch (e) { if(e.code === 'ESRCH') return false; throw e; } };
  const waitPid = async file => {
    for (let i = 0; i < 200; ++i) {
      if (fs.existsSync(file)) {
        const value = fs.readFileSync(file, 'utf8');
        assert.match(value, /^[1-9][0-9]*$/);
        return Number(value);
      }
      await sleep(25);
    }
    throw Error('child startup timeout');
  };
  const waitDead = async pid => {for(let i=0;i<200;i++){if(!alive(pid)) return; await sleep(25);} throw Error('descendant still alive: '+pid);};
  const collect = p => new Promise((resolve,reject)=>{let out='',err='';p.stdout.on('data',x=>out+=x);p.stderr.on('data',x=>err+=x);p.on('error',reject);p.on('close',(code,signal)=>resolve({code,signal,out,err}));});
  (async()=>{
    const expected=['', 'a b', 'quote"inside', 'trail\\', '混合'];
    const p=cp.spawn(supervisor,['--tray=false','--cwd',work,'--timeout','10s','--',launcher,process.execPath,self,'args',launcher,...expected],{windowsHide:true,stdio:['pipe','pipe','pipe']});
    p.stdin.end('stdin-marker');
    const result=await collect(p); assert.equal(result.code,77); assert.equal(result.err,'stderr-marker'); const record=JSON.parse(result.out); assert.equal(path.resolve(record.cwd),work); assert.deepEqual(record.args,expected); assert.equal(record.input,'stdin-marker'); console.log('argument/cwd/streams/exit: OK');
    const parent = name(launcher);
    if (process.env.NXVM_DESKTOP_LAUNCHER) assert.match(parent, /^test-probe-/);
    assert.match(record.desktop, /^test-probe-/);
    assert.notEqual(parent, record.desktop);
    const inherited = cp.execFileSync(supervisor, ['--tray=false','--timeout','10s','--',launcher,'--desktop-name'],
      {windowsHide:true,encoding:'utf8'}).trim();
    assert.equal(inherited, parent);
    console.log('supervised desktop', inherited, 'nested desktop', record.desktop);
    for (const mode of ['missing', 'quick', 'crash', 'pipe', 'kill']) {
      const start = performance.now();
      await Promise.all(Array.from({length: 3}, async (_, i) => {
        const marker = path.join(work, mode + i + '.pid');
        const args = mode === 'missing' ? [marker + '.exe'] :
          mode === 'kill' ? [process.execPath, self, 'child', marker, 'wait'] :
          [process.execPath, '-e', {
            quick: 'process.exit(23)',
            crash: 'process.abort()',
            pipe: "process.stdout.on('error',()=>process.exit(44)); process.stdout.write(Buffer.alloc(1048576))"
          }[mode]];
        const child = cp.spawn(launcher, args, {windowsHide:true, stdio:['ignore','pipe','pipe'], timeout:10000});
        if (mode === 'pipe') child.stdout.destroy();
        const done = collect(child);
        let pid;
        if (mode === 'kill') {
          pid = await waitPid(marker);
          assert(child.kill());
        }
        const result = await done;
        if (mode === 'kill') {
          assert(result.signal);
          await waitDead(pid);
        } else {
          assert.equal(result.signal, null);
          if (mode === 'crash') assert(result.code && result.code !== 1);
          else assert.equal(result.code, {missing:1, quick:23, pipe:44}[mode]);
        }
      }));
      console.log(mode, 'x3 closed in', Math.round(performance.now()-start), 'ms');
    }
    for(const test of ['timeout','direct-exit','supervisor-killed']) {
      const marker=path.join(work,test+'.pid');
      const args=['--tray=false','--timeout',test==='timeout'?'2s':'20s','--',launcher,process.execPath,self,'child',marker,test==='direct-exit'?'exit':'wait'];
      const run=cp.spawn(supervisor,args,{windowsHide:true,stdio:['ignore','pipe','pipe']});
      const done=collect(run); let pid;
      try {pid=await waitPid(marker); if(test==='supervisor-killed') run.kill(); const outcome=await done; if(test==='timeout') assert.equal(outcome.code,124); if(test==='direct-exit') assert.equal(outcome.code,0); await waitDead(pid); console.log(test+': OK');}
      finally {if(run.exitCode===null)run.kill(); await done; if(pid && alive(pid))try{process.kill(pid);}catch{}}
    }
  })().catch(e=>{console.error(e);process.exitCode=1});
}
