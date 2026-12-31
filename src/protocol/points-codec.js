const MAGIC = 0x31535450; // 'PTS1' LE
const HEADER_BYTES = 32;

function encodePoints(sample) {
    const points = sample.points;
    const payloadBytes = points.length;
    const buffer = Buffer.allocUnsafe(HEADER_BYTES + payloadBytes);
    let offset = 0;
    buffer.writeUInt32LE(MAGIC, offset);
    offset += 4;
    buffer.writeBigUInt64LE(BigInt(sample.sequence), offset);
    offset += 8;
    buffer.writeBigUInt64LE(BigInt(sample.captureTimestampUs), offset);
    offset += 8;
    buffer.writeUInt32LE(sample.count, offset);
    offset += 4;
    buffer.writeUInt32LE(sample.matrixWidth, offset);
    offset += 4;
    buffer.writeUInt32LE(sample.matrixHeight, offset);
    offset += 4;
    points.copy(buffer, offset);
    return buffer;
}

module.exports = { MAGIC, HEADER_BYTES, encodePoints };
