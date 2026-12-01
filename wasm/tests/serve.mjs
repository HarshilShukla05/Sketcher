import { createReadStream } from 'node:fs';
import { stat } from 'node:fs/promises';
import { createServer } from 'node:http';
import { extname } from 'node:path';

const mime = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.json': 'application/json' };

export async function serve(port = 0) {
    const server = createServer(async (req, res) => {
        const path = new URL(req.url, 'http://localhost').pathname;
        const match = /^\/demos\/sketcher\/([\w.-]+)$/.exec(path);
        const target = (path === '/projects/sketcher/demo/') ? new URL('./host.html', import.meta.url)
            : (match && match[1] !== '.' && match[1] !== '..') ? new URL('../dist/' + match[1], import.meta.url)
            : null;
        try {
            if (!target) throw new Error();
            const file = await stat(target);
            res.writeHead(200, { 'Content-Type': mime[extname(target.pathname)], 'Content-Length': file.size });
            createReadStream(target).pipe(res);
        } catch {
            res.writeHead(404).end();
        }
    });
    await new Promise((resolve) => server.listen(port, '127.0.0.1', resolve));
    return server;
}
