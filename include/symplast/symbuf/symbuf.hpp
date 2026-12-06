#include "skid.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <symplast/export.hpp>
#include <unordered_map>
#include <variant>
#include <vector>

namespace symplast::symbuf {
class Value {
public:
  enum class Type : uint8_t {
    Undefined = 0,
    Null = 1,
    Boolean = 2,
    Number = 3,
    String = 4,
    BigInt = 5,
    Array = 6,
    Object = 7,
    Int64 = 8
  };

  using Array = std::vector<Value>;
  using Object = std::unordered_map<std::string, Value>;

private:
  Type type_;
  std::variant<std::monostate, bool, double, std::string, Array, Object,
               int64_t>
      data;

public:
  Value() : type_(Type::Undefined), data(std::monostate{}) {}
  Value(std::nullptr_t) : type_(Type::Null), data(std::monostate{}) {}
  Value(bool v) : type_(Type::Boolean), data(v) {}

  template <typename T,
            std::enable_if_t<std::is_integral_v<T> &&
                                 !std::is_same_v<T, bool> && sizeof(T) < 8,
                             int> = 0>
  Value(T v) : type_(Type::Number), data(static_cast<double>(v)) {}

  template <typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
  Value(T v) : type_(Type::Number), data(static_cast<double>(v)) {}

  Value(const char *v) : type_(Type::String), data(std::string(v)) {}
  Value(std::string v) : type_(Type::String), data(std::move(v)) {}
  Value(Array v) : type_(Type::Array), data(std::move(v)) {}
  Value(Object v) : type_(Type::Object), data(std::move(v)) {}
  template <typename T,
            std::enable_if_t<std::is_integral_v<T> &&
                                 !std::is_same_v<T, bool> && sizeof(T) == 8,
                             int> = 0>
  Value(T v) : type_(Type::Int64) {
    if constexpr (std::is_unsigned_v<T>) {
      if (v > static_cast<T>(std::numeric_limits<int64_t>::max()))
        throw std::overflow_error(
            "uint64 > INT64_MAX: use Value::bigint instead");
    }
    data = static_cast<int64_t>(v);
  }

  static Value bigint(std::string digits) {
    Value s;
    s.type_ = Type::BigInt;
    s.data = std::move(digits);
    return s;
  }

  Type type() const { return type_; }
  bool isUndefined() const { return type_ == Type::Undefined; }
  bool isNull() const { return type_ == Type::Null; }

  template <typename T> T get() const {
    if constexpr (std::is_same_v<T, bool>) {
      if (type_ == Type::Boolean)
        return std::get<bool>(data);
      if (type_ == Type::Number)
        return std::get<double>(data) != 0.0;
      if (type_ == Type::Undefined || type_ == Type::Null)
        return false;
      throw std::runtime_error("symplast::symbuf::Value: not a boolean");
    } else if constexpr (std::is_same_v<T, int64_t>) {
      return static_cast<int64_t>(asInt64());
    } else if constexpr (std::is_arithmetic_v<T>) {
      return static_cast<T>(asNumber());
    } else if constexpr (std::is_same_v<T, std::string>) {
      if (type_ == Type::String || type_ == Type::BigInt)
        return std::get<std::string>(data);
      throw std::runtime_error("symplast::symbuf::Value: not a string");
    } else if constexpr (std::is_same_v<T, Array>) {
      if (type_ != Type::Array)
        throw std::runtime_error("symplast::symbuf::Value: not an array");
      return std::get<Array>(data);
    } else if constexpr (std::is_same_v<T, Object>) {
      if (type_ != Type::Object)
        throw std::runtime_error("symplast::symbuf::Value: not an object");
      return std::get<Object>(data);
    } else {
      static_assert(!sizeof(T *),
                    "symplast::symbuf::Value::get<T>: unsupported type");
    }
  }
  template <typename T> T get(const T &fallback) const {
    try {
      return get<T>();
    } catch (...) {
      return fallback;
    }
  }

  static Value int64(int64_t v) {
    Value s;
    s.type_ = Type::Int64;
    s.data = v;
    return s;
  }

private:
  int64_t asInt64() const {
    switch (type_) {
    case Type::Int64:
      return std::get<int64_t>(data);
    case Type::Number: {
      double d = std::get<double>(data);
      constexpr double kMin = -9223372036854775808.0; // -2^63
      constexpr double kMax = 9223372036854775808.0;  //  2^63
      if (!(d >= kMin && d < kMax))
        throw std::out_of_range("value out of int64 range");
      return static_cast<int64_t>(d);
    }
    case Type::Boolean:
      return std::get<bool>(data) ? 1 : 0;
    case Type::Undefined:
    case Type::Null:
      return 0;
    default:
      throw std::runtime_error("not convertible to int64");
    }
  }
  double asNumber() const {
    switch (type_) {
    case Type::Number:
      return std::get<double>(data);
    case Type::Boolean:
      return std::get<bool>(data) ? 1.0 : 0.0;
    case Type::Undefined:
    case Type::Null:
      return 0.0;
    default:
      throw std::runtime_error("symplast::symbuf::Value: not a number");
    }
  }
};

class BufferWriter {
public:
  std::vector<uint8_t> data;
  SYMPLAST_EXPORT void writeUint8(uint8_t);
  SYMPLAST_EXPORT void writeUint32(uint32_t);
  SYMPLAST_EXPORT void writeInt64(int64_t);
  SYMPLAST_EXPORT void writeFloat64(double);
  SYMPLAST_EXPORT void writeRaw(const void *pointer, size_t size);
  SYMPLAST_EXPORT void writeString(const std::string &);
};

class BufferReader {
private:
  size_t pos, size;
  const uint8_t *data;
  void need(size_t n) {
    if (pos + n > size)
      throw std::runtime_error(
          "symplast::symbuf::BufferReader: unexpected end of data");
  }

public:
  BufferReader(const uint8_t *data, size_t size)
      : data(data), size(size), pos(0) {}
  SYMPLAST_EXPORT uint8_t readUint8();
  SYMPLAST_EXPORT uint32_t readUint32();
  SYMPLAST_EXPORT int64_t readInt64();
  SYMPLAST_EXPORT double readFloat64();
  SYMPLAST_EXPORT std::string readString();
  SYMPLAST_EXPORT size_t remaining() const;
};

struct CallInfo {
  std::string funcName;
  std::vector<Value> args;
  std::string id;
};

inline void encodeValue(BufferWriter &writer, const Value &value) {
  using T = Value::Type;
  writer.writeUint8(static_cast<uint8_t>(value.type()));
  switch (value.type()) {
  case T::Undefined:
  case T::Null:
    break;
  case T::Boolean:
    writer.writeUint8(value.get<bool>() ? 1 : 0);
    break;
  case T::Int64:
    writer.writeInt64(value.get<int64_t>());
    break;
  case T::Number:
    writer.writeFloat64(value.get<double>());
    break;
  case T::String:
  case T::BigInt:
    writer.writeString(value.get<std::string>());
    break;
  case T::Array: {
    auto arr = value.get<Value::Array>();
    writer.writeUint32(static_cast<uint32_t>(arr.size()));
    for (auto &e : arr)
      encodeValue(writer, e);
    break;
  }
  case T::Object: {
    auto obj = value.get<Value::Object>();
    writer.writeUint32(static_cast<uint32_t>(obj.size()));
    for (auto &kv : obj) {
      writer.writeString(kv.first);
      encodeValue(writer, kv.second);
    }
    break;
  }
  }
}

struct EncodeCallReturnValue {
  std::vector<uint8_t> data;
  int64_t uniqueId;
};

inline EncodeCallReturnValue encodeCall(const std::string &funcName,
                                        const std::vector<Value> &args) {
  static SKIDGenerator skidGenerator{0, 0};
  BufferWriter w;
  int64_t id = skidGenerator.nextId();
  w.writeUint8(0x00);                                // flag
  w.writeString(std::to_string(id));                 // id
  w.writeString(funcName);                           // name
  w.writeUint32(static_cast<uint32_t>(args.size())); // argCount
  for (auto &a : args)                               // args
    encodeValue(w, a);
  return {std::move(w.data), id};
}

inline std::vector<uint8_t> encodeMessage(const Value data) {
  BufferWriter w;
  w.writeUint8(0x01);   // flag
  encodeValue(w, data); // value
  return std::move(w.data);
}

inline Value decodeValue(BufferReader &r) {
  using T = Value::Type;
  uint8_t tag = r.readUint8();
  switch (static_cast<T>(tag)) {
  case T::Undefined:
    return Value();
  case T::Null:
    return Value(nullptr);
  case T::Boolean:
    return Value(r.readUint8() != 0);
  case T::Number:
    return Value(r.readFloat64());
  case T::String:
    return Value(r.readString());
  case T::BigInt:
    return Value::bigint(r.readString());
  case T::Int64:
    return Value::int64(r.readInt64());
  case T::Array: {
    uint32_t n = r.readUint32();
    Value::Array arr;
    arr.reserve(n);
    for (uint32_t i = 0; i < n; ++i)
      arr.push_back(decodeValue(r));
    return Value(std::move(arr));
  }
  case T::Object: {
    uint32_t n = r.readUint32();
    Value::Object obj;
    for (uint32_t i = 0; i < n; ++i) {
      auto key = r.readString();
      obj.emplace(std::move(key), decodeValue(r));
    }
    return Value(std::move(obj));
  }
  default:
    throw std::runtime_error("Unknown type tag: " + std::to_string(tag));
  }
}

inline std::variant<CallInfo, Value> decode(const uint8_t *data, size_t len) {
  BufferReader r{data, len};
  switch (r.readUint8() /* Flag */) {
  case 0x00: { /* Call */
    CallInfo info;
    info.id = r.readString();
    info.funcName = r.readString();
    uint32_t argc = r.readUint32();
    info.args.reserve(argc);
    for (uint32_t i = 0; i < argc; ++i)
      info.args.push_back(decodeValue(r));
    return info;
    break;
  }
  case 0x01: { /* Message */
    return decodeValue(r);
    break;
  }
  default: {
    throw std::runtime_error("Invalid symbuf.");
  }
  }
}
} // namespace symplast::symbuf