const { encodeFrame } = require('./protocol/frame-codec');
const { idleMs, heartbeatMs } = require('./config');

function startFrameSession(binding) {
    const counts = { ok: 0, busy: 0, unchanged: 0, unavailable: 0 };
    let last = null;
    let lastBeat = Date.now();
    let client = null;
    let idleTimer = null;

    function beat(status) {
        const now = Date.now();
        if (now - lastBeat < heartbeatMs) {
            return;
        }
        lastBeat = now;
        const sequence = last ? last.sequence : 0;
        const width = last ? last.width : 0;
        const height = last ? last.height : 0;
        console.log(
            `frame status=${status} seq=${sequence} size=${width}x${height} ok=${counts.ok} busy=${counts.busy} unchanged=${counts.unchanged} unavailable=${counts.unavailable} client=${client ? 1 : 0}`
        );
        counts.ok = 0;
        counts.busy = 0;
        counts.unchanged = 0;
        counts.unavailable = 0;
    }

    function clearIdle() {
        if (idleTimer !== null) {
            clearTimeout(idleTimer);
            idleTimer = null;
        }
    }

    function scheduleIdle() {
        clearIdle();
        if (client) {
            return;
        }
        idleTimer = setTimeout(idlePoll, idleMs);
    }

    function idlePoll() {
        idleTimer = null;
        if (client) {
            return;
        }
        const sample = binding.readFrame();
        counts[sample.status] += 1;
        if (sample.status === 'ok') {
            last = sample;
        }
        beat(sample.status);
        scheduleIdle();
    }

    function sendStatus(ws, status) {
        if (ws.readyState === ws.OPEN) {
            ws.send(JSON.stringify({ status }));
        }
    }

    function onReady(ws) {
        if (ws !== client) {
            return;
        }
        const sample = binding.readFrame();
        counts[sample.status] += 1;
        if (sample.status === 'ok') {
            last = sample;
            beat(sample.status);
            if (ws.readyState === ws.OPEN) {
                ws.send(encodeFrame(sample), { binary: true });
            }
            return;
        }
        beat(sample.status);
        sendStatus(ws, sample.status);
    }

    function attach(ws) {
        if (client && client !== ws) {
            try {
                client.close(4000, 'replaced');
            } catch (_) {
                // ignore close races
            }
        }
        clearIdle();
        client = ws;

        ws.on('message', (data, isBinary) => {
            if (isBinary) {
                return;
            }
            const text = Buffer.isBuffer(data) ? data.toString('utf8') : String(data);
            if (text === 'ready') {
                onReady(ws);
            }
        });

        ws.on('close', () => {
            if (client === ws) {
                client = null;
                scheduleIdle();
            }
        });

        ws.on('error', () => {
            if (client === ws) {
                client = null;
                scheduleIdle();
            }
        });
    }

    scheduleIdle();

    return { attach };
}

module.exports = { startFrameSession };
