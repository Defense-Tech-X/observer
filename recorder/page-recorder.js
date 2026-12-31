const { spawn, spawnSync } = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

async function pageSocketUrl(port) {
    for (let attempt = 0; attempt < 50; attempt += 1) {
        try {
            const targets = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
            const page = targets.find((target) => target.type === 'page');
            if (page) return page.webSocketDebuggerUrl;
        } catch (_) {
            // Chrome is still starting
        }
        await sleep(200);
    }
    throw new Error('headless Chrome did not expose a page');
}

function startEncoder(outFile, fps) {
    return spawn('ffmpeg', [
        '-y', '-loglevel', 'error',
        '-use_wallclock_as_timestamps', '1',
        '-f', 'image2pipe', '-c:v', 'mjpeg', '-i', '-',
        '-vf', `fps=${fps},format=yuv420p`,
        '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '18',
        outFile,
    ], { stdio: ['pipe', 'inherit', 'inherit'] });
}

// Keeps one headless Chrome page open on the viewer and records it to MP4 on demand:
// the page stays the observer's only viewer, so a recording starts without a reconnect.
async function openPageRecorder({ url, chromePath, width, height, fps, debugPort }) {
    const profileDir = fs.mkdtempSync(path.join(os.tmpdir(), 'observer-recorder-'));
    const chrome = spawn(chromePath, [
        '--headless=new',
        `--remote-debugging-port=${debugPort}`,
        `--user-data-dir=${profileDir}`,
        `--window-size=${width},${height}`,
        '--hide-scrollbars',
        '--mute-audio',
        '--no-first-run',
        url,
    ], { stdio: 'ignore' });

    const socket = new WebSocket(await pageSocketUrl(debugPort));
    await new Promise((resolve) => socket.addEventListener('open', resolve, { once: true }));

    let nextId = 1;
    const send = (method, params = {}) => socket.send(JSON.stringify({ id: nextId++, method, params }));
    let encoder = null;
    let frames = 0;

    socket.addEventListener('message', (event) => {
        const message = JSON.parse(event.data);
        if (message.method !== 'Page.screencastFrame') return;
        send('Page.screencastFrameAck', { sessionId: message.params.sessionId });
        if (encoder) {
            encoder.stdin.write(Buffer.from(message.params.data, 'base64'));
            frames += 1;
        }
    });
    send('Emulation.setDeviceMetricsOverride', { width, height, deviceScaleFactor: 1, mobile: false });

    return {
        start(outFile) {
            fs.mkdirSync(path.dirname(outFile), { recursive: true });
            frames = 0;
            encoder = startEncoder(outFile, fps);
            send('Page.startScreencast', { format: 'jpeg', quality: 90, maxWidth: width, maxHeight: height });
        },
        async stop() {
            if (!encoder) return 0;
            send('Page.stopScreencast');
            const finished = encoder;
            encoder = null;
            finished.stdin.end();
            await new Promise((resolve) => finished.on('close', resolve));
            return frames;
        },
        close() {
            socket.close();
            spawnSync('taskkill', ['/PID', String(chrome.pid), '/T', '/F'], { stdio: 'ignore' });
            fs.rmSync(profileDir, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 });
        },
    };
}

module.exports = { openPageRecorder };
