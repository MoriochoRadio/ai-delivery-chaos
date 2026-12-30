// 밤 연습. 로봇마다 웹 워커 하나가 진짜로 훈련함
(function (root) {
  'use strict';
  const DC = root.DC; let urlOf = null;
  const BODY = `
  const DC=self.DC,m=DC.machine();let run=0;
  self.onmessage=e=>{const o=e.data;if(o.dogs){m.dogs(o.dogs);return;}if(o.stop){run=0;return;}
    const id=++run;m.train(o);const t0=Date.now();let s,last=0;
    const loop=()=>{if(run!==id){self.postMessage({id:o.id,end:true,brain:m.trained(),s});return;}
      const t=Date.now();do{s=m.iter();}while(Date.now()-t<120&&s.total<o.steps);
      const end=s.total>=o.steps;const show=end||Date.now()-last>1500;if(show)last=Date.now();
      self.postMessage({id:o.id,s,sec:(Date.now()-t0)/1000,end,brain:show?m.trained():null});if(!end)setTimeout(loop,0);};loop();};`;
  DC.trainer = function (dogs, onmsg) { if (!root.Worker) return null; try { if (!urlOf) urlOf = root.URL.createObjectURL(new root.Blob([DC.workerSource() + BODY], { type: 'text/javascript' })); const w = new root.Worker(urlOf); w.onmessage = e => onmsg(e.data); w.postMessage({ dogs }); return { start: o => w.postMessage(o), stop: () => w.postMessage({ stop: 1 }), kill: () => w.terminate(), raw: w }; } catch (e) { return null; } };
})(typeof globalThis !== 'undefined' ? globalThis : self);
