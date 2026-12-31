const binding = require('./binding');
const { host, port } = require('./config');
const { createWsServer } = require('./ws-server');
const { startFrameSession } = require('./frame-session');
const { startPointsSession } = require('./points-session');

const frameSession = startFrameSession(binding);
const pointsSession = startPointsSession(binding);

const server = createWsServer({
    host,
    port,
    onFrameConnection: (ws) => frameSession.attach(ws),
    onPointsConnection: (ws) => pointsSession.attach(ws),
});

function stop() {
    server.close();
    binding.close();
    process.exit(0);
}

process.on('SIGINT', stop);
process.on('SIGTERM', stop);
