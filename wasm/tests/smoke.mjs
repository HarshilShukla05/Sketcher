import assert from 'node:assert/strict';
import test from 'node:test';
import { readFile } from 'node:fs/promises';
import { chromium } from 'playwright';
import { serve } from './serve.mjs';

test('mount, sketch with mouse, union, extrude, export, reopen and remount', async () => {
    const server = await serve();
    const browser = await chromium.launch({
        executablePath: process.env.CHROMIUM_BIN,
        args: ['--enable-unsafe-swiftshader']
    });
    try {
        const page = await browser.newPage({ viewport: { width: 1440, height: 900 }, acceptDownloads: true });
        const errors = [];
        page.on('pageerror', (error) => errors.push(error.message));
        const assets = [];
        page.on('request', (request) => {
            if (request.url().includes('/demos/sketcher/')) assets.push(request.url());
        });
        await page.goto(`http://127.0.0.1:${server.address().port}/projects/sketcher/demo/?test`);
        assert.deepEqual(assets, []);
        await page.getByRole('button', { name: 'Start' }).click();
        const demo = page.locator('#demo');
        await page.waitForFunction(() => document.querySelector('#demo').dataset.status === 'Sketcher ready');
        const iframe = page.locator('iframe');
        const frame = await (await iframe.elementHandle()).contentFrame();

        async function state() { return frame.evaluate(() => window.sketcherState()); }
        async function widget(label) {
            await frame.waitForFunction((label) => window.sketcherState().widgets.some((w) => w.label === label), label);
            return (await state()).widgets.find((w) => w.label === label);
        }
        async function click(label, fx = .5, fy = .5) {
            const rect = await widget(label);
            const origin = await iframe.boundingBox();
            await page.mouse.click(origin.x + rect.x + rect.width * fx, origin.y + rect.y + rect.height * fy);
        }
        await click('2D Sketch Editor');
        await widget('Sketch canvas');
        for (const [x, y] of [[.33,.23],[.58,.23],[.58,.56],[.33,.56]]) await click('Sketch canvas', x, y);
        await click('Finish Shape');
        for (const [x, y] of [[.46,.38],[.73,.38],[.73,.71],[.46,.71]]) await click('Sketch canvas', x, y);
        await click('Finish Shape');
        assert.equal((await state()).outlines, 2);
        await click('Union');
        assert.equal((await state()).contours, 1);
        await click('Extrude');
        await click('OK');
        await widget('3D viewport');
        assert.equal((await state()).triangles, 28);
        await click('Save File');
        const [download] = await Promise.all([page.waitForEvent('download'), click('OK')]);
        const obj = await readFile(await download.path(), 'utf8');
        assert.equal(download.suggestedFilename(), 'sketcher.obj');
        assert.equal(obj.split('\n').filter((line) => line.startsWith('f ')).length, 28);
        const [chooser] = await Promise.all([page.waitForEvent('filechooser'), click('Load File')]);
        await chooser.setFiles({ name: 'reopened.obj', mimeType: 'text/plain', buffer: Buffer.from(obj) });
        await frame.waitForFunction(() => window.sketcherState().status?.includes('reopened.obj'));
        assert.equal((await state()).triangles, 28);
        await click('Save File');
        await click('Input');
        await page.keyboard.press('Control+a');
        await page.keyboard.type('solid.stl');
        const [stlDownload] = await Promise.all([page.waitForEvent('download'), click('OK')]);
        const stl = await readFile(await stlDownload.path(), 'utf8');
        assert.equal(stlDownload.suggestedFilename(), 'solid.stl');
        assert.equal((stl.match(/facet normal/g) ?? []).length, 28);
        const [stlChooser] = await Promise.all([page.waitForEvent('filechooser'), click('Load File')]);
        await stlChooser.setFiles({ name: 'reopened.stl', mimeType: 'application/sla', buffer: Buffer.from(stl) });
        await frame.waitForFunction(() => window.sketcherState().status?.includes('reopened.stl'));
        assert.equal((await state()).triangles, 28);
        await click('3D viewport');
        await page.keyboard.press('Escape');
        await page.waitForFunction(() => document.activeElement.id === 'demo');
        await page.getByRole('button', { name: 'Stop' }).click();
        assert.equal(await iframe.count(), 0);
        await page.getByRole('button', { name: 'Start' }).click();
        await page.waitForFunction(() => document.querySelector('#demo').dataset.status === 'Sketcher ready');
        assert.equal(await demo.locator('iframe').count(), 1);
        assert.deepEqual(errors, []);
    } finally {
        await browser.close();
        server.close();
    }
});
