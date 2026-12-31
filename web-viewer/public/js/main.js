import { FRAME_WS_URL, POINTS_WS_URL } from './config.js';
import { startFrameCycle } from './frame-cycle.js';
import { startPointsCycle } from './points-cycle.js';

const frameCanvas = document.getElementById('frame-canvas');
const pointsCanvas = document.getElementById('points-canvas');
const frameStatus = document.getElementById('frame-status');
const pointsStatus = document.getElementById('points-status');

startFrameCycle({
    url: FRAME_WS_URL,
    canvas: frameCanvas,
    statusEl: frameStatus,
});

startPointsCycle({
    url: POINTS_WS_URL,
    canvas: pointsCanvas,
    statusEl: pointsStatus,
});
