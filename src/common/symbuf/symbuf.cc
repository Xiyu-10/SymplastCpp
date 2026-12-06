#include <cstdint>
#include <symplast/symbuf/symbuf.hpp>

namespace symplast::symbuf {
// BufferWriter
void BufferWriter::writeUint8(uint8_t val) { data.push_back(val); }

void BufferWriter::writeUint32(uint32_t val) {
  data.push_back(uint8_t(val));
  data.push_back(uint8_t(val >> 8));
  data.push_back(uint8_t(val >> 16));
  data.push_back(uint8_t(val >> 24));
}

void BufferWriter::writeInt64(int64_t val) {
  uint64_t u;
  std::memcpy(&u, &val, 8);
  for (int i = 0; i < 8; ++i)
    data.push_back(uint8_t(u >> (8 * i)));
}

void BufferWriter::writeFloat64(double val) {
  uint64_t bits;
  std::memcpy(&bits, &val, 8);
  for (int i = 0; i < 8; ++i)
    data.push_back(uint8_t(bits >> (8 * i)));
}

void BufferWriter::writeRaw(const void *pointer, size_t size) {
  const uint8_t *b = static_cast<const uint8_t *>(pointer);
  data.insert(data.end(), b, b + size);
}

void BufferWriter::writeString(const std::string &s) {
  writeUint32(static_cast<uint32_t>(s.size()));
  writeRaw(s.data(), s.size());
}

// BufferReader
uint8_t BufferReader::readUint8() {
  need(1);
  return data[pos++];
}

uint32_t BufferReader::readUint32() {
  need(4);
  uint32_t v = uint32_t(data[pos]) | (uint32_t(data[pos + 1]) << 8) |
               (uint32_t(data[pos + 2]) << 16) |
               (uint32_t(data[pos + 3]) << 24);
  pos += 4;
  return v;
}

int64_t BufferReader::readInt64() {
  need(8);
  uint64_t u = 0;
  for (int i = 0; i < 8; ++i)
    u |= uint64_t(data[pos + i]) << (8 * i);
  pos += 8;
  return static_cast<int64_t>(u);
}

double BufferReader::readFloat64() {
  need(8);
  uint64_t bits = 0;
  for (int i = 0; i < 8; ++i)
    bits |= uint64_t(data[pos + i]) << (8 * i);
  pos += 8;
  double d;
  std::memcpy(&d, &bits, 8);
  return d;
}

std::string BufferReader::readString() {
  uint32_t n = readUint32();
  need(n);
  std::string s(reinterpret_cast<const char *>(data + pos), n);
  pos += n;
  return s;
}

size_t BufferReader::remaining() const { return size - pos; }
}; // namespace symplast::symbuf