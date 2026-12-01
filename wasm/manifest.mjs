import { readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { execFileSync } from 'node:child_process';
import { brotliCompressSync, constants } from 'node:zlib';

const dist = process.argv[2];
const names = ['demo.js', 'runner.js', 'runner.html', 'qtloader.js', 'Sketcher.js', 'Sketcher.wasm', 'LICENSE', 'THIRD_PARTY.md'];
const assets = names.map((name) => [name, readFileSync(join(dist, name))]);
const compressed = Object.fromEntries(assets.map(([name, content]) => [
    name,
    brotliCompressSync(content, { params: { [constants.BROTLI_PARAM_QUALITY]: 11 }}).length
]));
console.log(JSON.stringify(compressed, null, 2));
if (compressed['demo.js'] > 300_000 || Object.values(compressed).reduce((a, b) => a + b) > 25_000_000)
    throw new Error('The compressed demo exceeds the portfolio size budget.');
writeFileSync(join(dist, 'manifest.json'), JSON.stringify({
    slug: 'sketcher',
    version: '0.1.0',
    repo: 'HarshilShukla05/Sketcher',
    commit: execFileSync('git', ['rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(),
    built_at: new Date().toISOString(),
    entry: 'demo.js',
    initial_bytes: assets[0][1].length,
    total_bytes: assets.reduce((sum, [, content]) => sum + content.length, 0)
}, null, 2) + '\n');
