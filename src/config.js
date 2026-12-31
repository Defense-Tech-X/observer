const port = Number.parseInt(process.env.OBSERVER_WS_PORT || '8787', 10);
const host = process.env.OBSERVER_WS_HOST || '0.0.0.0';

module.exports = {
    host,
    port: Number.isFinite(port) && port > 0 ? port : 8787,
    idleMs: 100,
    heartbeatMs: 1000,
};
