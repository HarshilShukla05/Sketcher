const params = new URLSearchParams(location.search);
const report = (message) => parent.postMessage({ type: 'sketcher-status', message }, location.origin);
const screen = document.querySelector('#screen');
const color = (key, fallback) => {
    const value = params.get(key);
    const canvas = document.createElement('canvas');
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = fallback;
    if (value && CSS.supports('color', value)) ctx.fillStyle = value;
    ctx.fillRect(0, 0, 1, 1);
    const [r, g, b] = ctx.getImageData(0, 0, 1, 1).data;
    return '#' + [r, g, b].map((part) => part.toString(16).padStart(2, '0')).join('');
};

async function fetchWasm() {
    const response = await fetch(new URL('./Sketcher.wasm', import.meta.url));
    if (!response.ok) throw new Error('WASM request returned ' + response.status);
    if (!response.body) return new Uint8Array(await response.arrayBuffer());

    // For compressed transfer, response.body is decompressed and content-length is not comparable.
    const total = response.headers.get('content-encoding') ? 0 : Number(response.headers.get('content-length'));
    const reader = response.body.getReader();
    const parts = [];
    let received = 0;
    let displayed = -1;
    const mb = (bytes) => (bytes / 1_000_000).toFixed(1);
    while (true) {
        const { done, value } = await reader.read();
        if (done) break;
        parts.push(value);
        received += value.length;
        const step = Math.floor(received / 100_000);
        if (step !== displayed) {
            displayed = step;
            report('Loading Sketcher: ' + mb(received) + (total ? ' / ' + mb(total) : '') + ' MB');
        }
    }
    const joined = new Uint8Array(received);
    let offset = 0;
    for (const part of parts) {
        joined.set(part, offset);
        offset += part.length;
    }
    return joined;
}

try {
    const wasmBinary = await fetchWasm();
    const bg = color('bg', '#141414');
    screen.style.background = bg;
    // Select Qt's input/file-download fallback inside this iframe. It works on
    // browsers without the File System Access API and keeps exports as downloads.
    window.showOpenFilePicker = undefined;
    const instance = await qtLoad({
        wasmBinary,
        locateFile: (name) => new URL('./' + name, import.meta.url).href,
        arguments: [bg, color('fg', '#efefef'), color('border', '#737373')],
        qt: {
            entryFunction: Sketcher_entry,
            containerElements: [screen],
            fontDpi: 96,
            onExit({ crashed }) {
                if (crashed) report('Sketcher stopped unexpectedly. Reload the demo to try again.');
            }
        }
    });
    if (params.has('test')) {
        window.sketcherState = () => {
            instance._sketcherTestState();
            return window.__sketcherState;
        };
    }
    requestAnimationFrame(() => requestAnimationFrame(() => report('Sketcher ready')));
    window.addEventListener('keydown', (event) => {
        if (event.key !== 'Escape' || event.defaultPrevented) return;
        if (instance._sketcherEscape()) {
            event.preventDefault();
            event.stopPropagation();
        }
    }, true);
} catch (error) {
    console.error(error);
    report('Sketcher could not start in this browser.');
    parent.postMessage({ type: 'sketcher-failure' }, location.origin);
}
