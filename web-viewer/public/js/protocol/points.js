const MAGIC = 0x31535450; // 'PTS1' LE
const HEADER_BYTES = 32;

export function decodePoints(buffer) {
    if (buffer.byteLength < HEADER_BYTES) {
        throw new Error('points packet too short');
    }
    const view = new DataView(buffer);
    const magic = view.getUint32(0, true);
    if (magic !== MAGIC) {
        throw new Error(`bad points magic 0x${magic.toString(16)}`);
    }
    const sequence = Number(view.getBigUint64(4, true));
    const captureTimestampUs = Number(view.getBigUint64(12, true));
    const count = view.getUint32(20, true);
    const matrixWidth = view.getUint32(24, true);
    const matrixHeight = view.getUint32(28, true);
    const POINT_BYTES = 24; // TrackId u64 + x f32 + y f32 + trackError f32 + pad
    const expected = count * POINT_BYTES;
    if (buffer.byteLength < HEADER_BYTES + expected) {
        throw new Error('points payload truncated');
    }
    const points = [];
    let offset = HEADER_BYTES;
    for (let i = 0; i < count; i += 1) {
        points.push({
            id: Number(view.getBigUint64(offset, true)),
            x: view.getFloat32(offset + 8, true),
            y: view.getFloat32(offset + 12, true),
            trackError: view.getFloat32(offset + 16, true),
        });
        offset += POINT_BYTES;
    }
    return {
        sequence,
        captureTimestampUs,
        count,
        matrixWidth,
        matrixHeight,
        points,
    };
}
