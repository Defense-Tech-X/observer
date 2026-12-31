const http = require('http');
const { WebSocketServer } = require('ws');

function createWsServer({ host, port, onFrameConnection, onPointsConnection }) {
    const server = http.createServer((_req, res) => {
        res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end('observer ws api only\n');
    });

    const wss = new WebSocketServer({ noServer: true });

    server.on('upgrade', (request, socket, head) => {
        const { pathname } = new URL(request.url || '/', `http://${request.headers.host || 'localhost'}`);
        if (pathname === '/ws/frame') {
            wss.handleUpgrade(request, socket, head, (ws) => {
                onFrameConnection(ws);
            });
            return;
        }
        if (pathname === '/ws/points') {
            wss.handleUpgrade(request, socket, head, (ws) => {
                onPointsConnection(ws);
            });
            return;
        }
        socket.destroy();
    });

    server.listen(port, host, () => {
        console.log(`observer ws listening on ws://${host}:${port}/ws/frame|points`);
    });

    return {
        close() {
            wss.close();
            server.close();
        },
    };
}

module.exports = { createWsServer };
