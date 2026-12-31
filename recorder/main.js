const path = require('path');

const binding = require('../src/binding');
const config = require('./config');
const { openPageRecorder } = require('./page-recorder');

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

// Records the viewer for each calibrate flight: from its FlightSignal start
// to its end plus a short tail, into <outDir>/<flightId>.mp4.
async function main() {
    const page = await openPageRecorder({
        url: config.viewerUrl,
        chromePath: config.chromePath,
        width: config.width,
        height: config.height,
        fps: config.fps,
        debugPort: config.debugPort,
    });
    let stopping = false;
    let recording = null;
    let lastRecordedStart = null;

    async function finish(reason) {
        const { file, since } = recording;
        recording = null;
        const frames = await page.stop();
        const seconds = ((Date.now() - since) / 1000).toFixed(1);
        console.log(`saved ${file}: ${seconds} s, ${frames} frames (${reason})`);
    }

    async function shutdown() {
        if (stopping) return;
        stopping = true;
        if (recording) await finish('recorder stopped');
        page.close();
        binding.close();
        process.exit(0);
    }
    process.on('SIGINT', shutdown);
    process.on('SIGTERM', shutdown);

    console.log(`recorder: viewer ${config.viewerUrl}, waiting for a calibrate flight (Ctrl+C to quit)`);
    while (!stopping) {
        const signal = binding.readFlightSignal();
        const ok = signal.status === 'ok';
        const underWay = ok && signal.started !== signal.ended;

        if (!recording && underWay && signal.started !== lastRecordedStart) {
            const file = path.join(config.outDir, `${signal.flightId}.mp4`);
            recording = { file, started: signal.started, since: Date.now() };
            lastRecordedStart = signal.started;
            page.start(file);
            console.log(`recording flight ${signal.flightId} -> ${file}`);
        } else if (recording) {
            const over = ok && (signal.ended >= recording.started || signal.started !== recording.started);
            const tooLong = Date.now() - recording.since > config.maxSeconds * 1000;
            if (over || tooLong) {
                if (over) await sleep(config.tailMs);
                await finish(over ? 'flight ended' : `no end signal in ${config.maxSeconds} s`);
            }
        }
        await sleep(config.pollMs);
    }
}

main().catch((err) => {
    console.error(err.message);
    process.exit(1);
});
