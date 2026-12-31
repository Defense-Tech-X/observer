import { decodePoints } from './protocol/points.js';

export function startPointsCycle({ url, canvas, statusEl }) {
    const ctx = canvas.getContext('2d', { alpha: true });
    let socket = null;
    let closed = false;

    function setStatus(text) {
        if (statusEl) {
            statusEl.textContent = text;
        }
    }

    function sendReady() {
        if (closed || !socket || socket.readyState !== WebSocket.OPEN) {
            return;
        }
        socket.send('ready');
    }

    function afterPaint(statusText) {
        setStatus(statusText);
        requestAnimationFrame(() => {
            sendReady();
        });
    }

    function draw(sample) {
        if (canvas.width !== sample.matrixWidth || canvas.height !== sample.matrixHeight) {
            canvas.width = sample.matrixWidth || 1;
            canvas.height = sample.matrixHeight || 1;
        }
        ctx.clearRect(0, 0, canvas.width, canvas.height);

        ctx.fillStyle = '#ffb000';
        for (const point of sample.points) {
            ctx.fillRect(point.x - 1.5, point.y - 1.5, 3, 3);
        }
    }

    function onSnapshot(buffer) {
        try {
            const sample = decodePoints(buffer);
            draw(sample);
            afterPaint(`points ok seq=${sample.sequence} n=${sample.count}`);
        } catch (err) {
            afterPaint(`points decode error: ${err.message}`);
        }
    }

    function onMessage(event) {
        if (typeof event.data === 'string') {
            let status = 'unknown';
            try {
                status = JSON.parse(event.data).status || status;
            } catch (_) {
                status = event.data;
            }
            afterPaint(`points ${status}`);
            return;
        }
        const buffer = event.data;
        if (buffer instanceof ArrayBuffer) {
            onSnapshot(buffer);
            return;
        }
        buffer.arrayBuffer().then(onSnapshot);
    }

    function connect() {
        if (closed) {
            return;
        }
        setStatus('points connecting…');
        socket = new WebSocket(url);
        socket.binaryType = 'arraybuffer';
        socket.addEventListener('open', () => {
            setStatus('points connected');
            sendReady();
        });
        socket.addEventListener('message', onMessage);
        socket.addEventListener('close', () => {
            setStatus('points disconnected');
            if (!closed) {
                setTimeout(connect, 1000);
            }
        });
        socket.addEventListener('error', () => {
            setStatus('points socket error');
        });
    }

    connect();

    return {
        stop() {
            closed = true;
            if (socket) {
                socket.close();
            }
        },
    };
}
