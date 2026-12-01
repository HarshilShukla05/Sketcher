const asset = (name) => new URL('./' + name, import.meta.url);

export async function mount(el, { theme = 'dark', reducedMotion = false, onStatus } = {}) {
    const widget = document.createElement('section');
    const root = widget.attachShadow({ mode: 'open' });
    root.innerHTML = `
        <style>
            :host { display: block; color: var(--fg, inherit); font-family: var(--font-mono, monospace) }
            .layout { display: grid; grid-template-columns: minmax(0, 1fr) minmax(12rem, 17rem); gap: 1rem }
            iframe { display: block; width: 100%; height: 39rem; border: 1px solid var(--border, #777); box-sizing: border-box }
            details { padding: .4rem 0; border-top: 1px solid var(--border, #777) }
            p, li { font-size: .91rem; line-height: 1.55 }
            ol { padding-left: 1.45rem }
            summary { cursor: pointer; padding: .4rem 0 }
            .status:empty { display: none }
            @media (max-width: 60rem) { .layout { grid-template-columns: minmax(0, 1fr) } }
            @media (max-width: 36rem) { iframe { height: 32rem } }
        </style>
        <p class="status" role="status" aria-live="polite"></p>
        <div class="layout">
          <div class="runner"></div>
          <aside aria-label="Sketcher controls">
            <details open>
              <summary>Build a robot</summary>
              <ol>
                <li>Open <strong>2D Sketch Editor</strong> and enable <strong>Robot guide</strong>.</li>
                <li>Follow the numbered body points. Click <strong>Finish Shape</strong>.</li>
                <li>Follow the head points and click <strong>Finish Shape</strong> again.</li>
                <li>Choose <strong>Union</strong>, then <strong>Extrude</strong>. Try a depth of 35.</li>
                <li>Drag to orbit. In <strong>Save File</strong>, name your model <strong>robot.obj</strong> or <strong>robot.stl</strong>.</li>
              </ol>
              <p>Change the outline or leave the guide off to draw your own robot.</p>
            </details>
            <details>
              <summary>Other modeling tools</summary>
              <p>Click to place corners. Finish closes each polygon. Union combines the first two outlines, Intersection keeps their overlap, and Subtraction cuts one out of the other.</p>
              <p>Clear Result removes the Boolean overlay. New Sketch clears the drawing. Extrude accepts one filled outline with no holes.</p>
              <p>Bézier Mode uses four clicks per cubic. Intersection marks curve crossings in that mode. Triangle test clips two sketched triangles. STL pair takes one local STL per click.</p>
              <p>Use Transform to move, rotate or scale a model. Drag to orbit, scroll over the 3D view to zoom, and toggle Triangle edges to inspect triangulation. Use Load File for local OBJ or STL. Press Escape outside a dialog to return to the page. Best with a mouse.</p>
            </details>
          </aside>
        </div>`;
    const status = root.querySelector('.status');
    const tell = (message) => {
        status.textContent = message;
        onStatus?.(message);
    };
    el.append(widget);
    const probe = typeof WebAssembly === 'object'
        ? document.createElement('canvas').getContext('webgl2') : null;
    if (!probe) {
        tell('Sketcher needs a browser with WebAssembly and WebGL2.');
        root.querySelector('.layout').remove();
        el.dispatchEvent(new CustomEvent('sketcher-error', { bubbles: true }));
        return { unmount: () => widget.remove() };
    }

    probe.getExtension('WEBGL_lose_context')?.loseContext();
    const palette = getComputedStyle(el);
    const url = asset('runner.html');
    const fallback = theme === 'light' ? ['#ffffff', '#171717', '#808080'] : ['#141414', '#efefef', '#737373'];
    ['--bg', '--fg', '--border'].forEach((key, i) => {
        url.searchParams.set(key.slice(2), palette.getPropertyValue(key).trim() || fallback[i]);
    });
    if (reducedMotion) url.searchParams.set('reducedMotion', '1');
    if (new URLSearchParams(location.search).has('test')) url.searchParams.set('test', '1');
    const frame = document.createElement('iframe');
    frame.title = 'Sketcher drawing and modeling workspace';
    frame.src = url;
    const hostCanFocus = el.hasAttribute('tabindex');
    if (!hostCanFocus) el.tabIndex = -1;

    const listener = (event) => {
        if (event.source !== frame.contentWindow || event.origin !== url.origin) return;
        if (event.data?.type === 'sketcher-status') tell(String(event.data.message));
        if (event.data?.type === 'sketcher-escape') el.focus({ preventScroll: true });
        if (event.data?.type === 'sketcher-failure') {
            frame.remove();
            el.dispatchEvent(new CustomEvent('sketcher-error', { bubbles: true }));
        }
    };
    window.addEventListener('message', listener);
    tell('Loading Sketcher…');
    root.querySelector('.runner').append(frame);

    // The iframe owns the Qt event loop and WebGL context; removing it disposes both.
    return {
        unmount() {
            window.removeEventListener('message', listener);
            widget.remove();
            if (!hostCanFocus) el.removeAttribute('tabindex');
        }
    };
}
