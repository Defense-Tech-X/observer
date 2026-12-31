const MAGIC = 0x314d5246; // 'FRM1' LE
const HEADER_BYTES = 36;

export function decodeFrame(buffer) {
    if (buffer.byteLength < HEADER_BYTES) {
        throw new Error('frame packet too short');
    }
    const view = new DataView(buffer);
    const magic = view.getUint32(0, true);
    if (magic !== MAGIC) {
        throw new Error(`bad frame magic 0x${magic.toString(16)}`);
    }
    const sequence = Number(view.getBigUint64(4, true));
    const captureTimestampUs = Number(view.getBigUint64(12, true));
    const width = view.getUint32(20, true);
    const height = view.getUint32(24, true);
    const stride = view.getUint32(28, true);
    const payloadBytes = view.getUint32(32, true);
    if (buffer.byteLength < HEADER_BYTES + payloadBytes) {
        throw new Error('frame payload truncated');
    }
    const pixels = new Uint8Array(buffer, HEADER_BYTES, payloadBytes);
    return { sequence, captureTimestampUs, width, height, stride, pixels };
}
