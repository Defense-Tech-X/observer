const path = require('path');

const env = process.env;

module.exports = {
    viewerUrl: env.OBSERVER_VIEWER_URL || 'http://127.0.0.1:8788/',
    outDir: env.OBSERVER_RECORD_DIR || path.resolve(__dirname, '..', '..', 'media'),
    chromePath: env.OBSERVER_CHROME || 'C:/Program Files/Google/Chrome/Application/chrome.exe',
    width: 1920,
    height: 1080,
    fps: Number(env.OBSERVER_RECORD_FPS || 25),
    debugPort: 9333,
    pollMs: 50,
    tailMs: 2000,
    maxSeconds: 180,
};
