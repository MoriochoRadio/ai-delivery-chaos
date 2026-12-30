// 각 파일을 페이지에서 실행하고, 같은 글자를 모아 웹 워커에도 넘깁니다.
(function (root) {
  root.DC = root.DC || {}; root.DC_PARTS = [];
  root.DC_PART = def => { root.DC_PARTS.push('(' + def + ')(self);'); def(root); };
  root.DC.workerSource = () => 'self.DC={};self.CHAOS_WASM=' + JSON.stringify(root.CHAOS_WASM || '') + ';' + root.DC_PARTS.join('\n');
})(typeof globalThis !== 'undefined' ? globalThis : self);
