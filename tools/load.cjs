// 브라우저용 파일을 node에서 그대로 읽어 씀
const fs = require('fs'), path = require('path'), vm = require('vm');
module.exports = function load(extra) { for (const f of ['chaos.wasm.js', 'part.js', 'sim.js', 'brain.js'].concat(extra || [])) vm.runInThisContext(fs.readFileSync(path.join(__dirname, '../src', f), 'utf8'), { filename: f }); return globalThis.DC; };
module.exports.bin = f => { const b = fs.readFileSync(f), h = new Int32Array(b.buffer.slice(b.byteOffset, b.byteOffset + 16)); return { kind: h[0], brain: new Float32Array(b.buffer.slice(b.byteOffset + 16)) }; };
