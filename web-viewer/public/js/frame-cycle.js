import { decodeFrame } from './protocol/frame.js';

function grayToImageData(width, height, stride, pixels) {
    const image = new ImageData(width, height);
    const out = image.data;
    for (let y = 0; y < height; y += 1) {
        const row = y * stride;
        for (let x = 0; x < width; x += 1) {
            const g = pixels[row + x];
            const i = (y * width + x) * 4;
            out[i] = g;
            out[i + 1] = g;
            out[i + 2] = g;
            out[i + 3] = 255;
        }
    }
    return image;
}

export function startFrameCycle({ url, canvas, statusEl }) {
    const ctx = canvas.getContext('2d', { alpha: false });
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

    function onSnapshot(buffer) {
        try {
            const sample = decodeFrame(buffer);
            if (canvas.width !== sample.width || canvas.height !== sample.height) {
                canvas.width = sample.width;
                canvas.height = sample.height;
            }
            ctx.putImageData(
                grayToImageData(sample.width, sample.height, sample.stride, sample.pixels),
                0,
                0
            );
            afterPaint(`frame ok seq=${sample.sequence} ${sample.width}x${sample.height}`);
        } catch (err) {
            afterPaint(`frame decode error: ${err.message}`);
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
            afterPaint(`frame ${status}`);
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
        setStatus('frame connecting…');
        socket = new WebSocket(url);
        socket.binaryType = 'arraybuffer';
        socket.addEventListener('open', () => {
            setStatus('frame connected');
            sendReady();
        });
        socket.addEventListener('message', onMessage);
        socket.addEventListener('close', () => {
            setStatus('frame disconnected');
            if (!closed) {
                setTimeout(connect, 1000);
            }
        });
        socket.addEventListener('error', () => {
            setStatus('frame socket error');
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
