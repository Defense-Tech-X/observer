const MAGIC = 0x314d5246; // 'FRM1' LE
const HEADER_BYTES = 36;

function encodeFrame(sample) {
    const pixels = sample.pixels;
    const payloadBytes = pixels.length;
    const buffer = Buffer.allocUnsafe(HEADER_BYTES + payloadBytes);
    let offset = 0;
    buffer.writeUInt32LE(MAGIC, offset);
    offset += 4;
    buffer.writeBigUInt64LE(BigInt(sample.sequence), offset);
    offset += 8;
    buffer.writeBigUInt64LE(BigInt(sample.captureTimestampUs), offset);
    offset += 8;
    buffer.writeUInt32LE(sample.width, offset);
    offset += 4;
    buffer.writeUInt32LE(sample.height, offset);
    offset += 4;
    buffer.writeUInt32LE(sample.stride, offset);
    offset += 4;
    buffer.writeUInt32LE(payloadBytes, offset);
    offset += 4;
    pixels.copy(buffer, offset);
    return buffer;
}

module.exports = { MAGIC, HEADER_BYTES, encodeFrame };
