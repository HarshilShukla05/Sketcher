import { chromium } from 'playwright';
import { serve } from './serve.mjs';
import assert from 'node:assert/strict';

const server = await serve();
const browser = await chromium.launch({
    executablePath: process.env.CHROMIUM_BIN,
    args: ['--enable-unsafe-swiftshader']
});
const output = process.env.SKETCHER_EVIDENCE;
const width = Number(process.env.SKETCHER_WIDTH || 1440);
const theme = process.env.SKETCHER_THEME || 'dark';

try {
    const page = await browser.newPage({ viewport: { width, height: 880 }, acceptDownloads: true });
    await page.goto(`http://127.0.0.1:${server.address().port}/projects/sketcher/demo/?test&theme=${theme}`);
    const start = performance.now();
    await page.getByRole('button', { name: 'Start' }).click();
    await page.waitForFunction(() => document.querySelector('#demo').dataset.status === 'Sketcher ready');
    const iframe = page.locator('iframe');
    const frame = await (await iframe.elementHandle()).contentFrame();
    const first = await frame.evaluate(() => window.sketcherFirstFrame ?? null);
    const elapsed = performance.now() - start;
    const state = () => frame.evaluate(() => window.sketcherState());
    async function widget(label) {
        await frame.waitForFunction((label) => window.sketcherState().widgets.some((w) => w.label === label), label);
        const w = (await state()).widgets.find((w) => w.label === label);
        const origin = await iframe.boundingBox();
        return { ...w, x: w.x + origin.x + 1, y: w.y + origin.y + 1 };
    }
    async function click(label) {
        const r = await widget(label);
        await page.mouse.click(r.x + r.width / 2, r.y + r.height / 2);
    }
    async function snapshot(name) {
        if (output) await page.screenshot({ path: `${output}/${name}-${theme}-${width}.png` });
    }
    await click('2D Sketch Editor');
    await click('Robot guide');
    await snapshot('guide');
    const body = [[4,4],[10,4],[12,5],[13,8],[11,8],[10,7],[10,12],[8,12],
        [8,9],[6,9],[6,12],[4,12],[4,7],[3,8],[1,8],[2,5]];
    const head = [[5.5,4.5],[5.5,2],[6,1.4],[8,1.4],[8.5,2],[8.5,4.5]];
    const r = await widget('Sketch canvas');
    const unit = Math.min(r.width / 16, r.height / 14);
    for (const shape of [body, head]) {
        for (const [x, y] of shape)
            await page.mouse.click(r.x + r.width / 2 + (x - 7) * unit,
                r.y + r.height / 2 + (y - 7) * unit);
        await click('Finish Shape');
    }
    assert.equal((await state()).outlines, 2);
    await click('Union');
    assert.equal((await state()).contours, 1);
    await snapshot('robot-union');
    await click('Extrude');
    await click('Input');
    await page.keyboard.press('Control+a');
    await page.keyboard.type('35');
    await click('OK');
    assert.equal((await state()).triangles, 84);
    const viewport = await widget('3D viewport');
    const x = viewport.x + viewport.width / 2;
    const y = viewport.y + viewport.height / 2;
    await page.mouse.move(x, y);
    await page.mouse.down();
    await page.mouse.move(x + 28, y - 16, { steps: 12 });
    await page.mouse.up();

    await snapshot('robot-solid');
    // Feed successive pointer updates and count only Qt's presented viewer frames.
    await page.mouse.move(x, y);
    await page.mouse.down();
    const before = await frame.evaluate(() => [performance.now(), window.sketcherFrameCount]);
    for (let i = 0; i < 120; i++)
        await page.mouse.move(x + Math.sin(i / 12) * 30, y + Math.cos(i / 12) * 15);
    await page.mouse.up();
    const after = await frame.evaluate(() => [performance.now(), window.sketcherFrameCount]);
    console.log(JSON.stringify({ width, theme, ready_ms: Math.round(elapsed),
        iframe_first_frame_ms: first && Math.round(first), frames: after[1] - before[1],
        duration_ms: Math.round(after[0] - before[0]),
        frames_per_second: Math.round((after[1] - before[1]) * 1000 / (after[0] - before[0])) }));
} finally {
    await browser.close();
    server.close();
}
