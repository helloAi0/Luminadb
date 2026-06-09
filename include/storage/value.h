#ifndef LUMINADB_VALUE_H
#define LUMINADB_VALUE_H

#include "catalog/schema.h"
#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace luminadb {

class Value {
public:
    Value() : type_(TypeId::INTEGER), integer_(0) {}
    Value(int32_t val) : type_(TypeId::INTEGER), integer_(val) {}
    Value(std::string val) : type_(TypeId::VARCHAR), varchar_(std::move(val)) {}

    TypeId GetType() const { return type_; }

    int32_t GetAsInteger() const {
        if (type_ != TypeId::INTEGER) throw std::runtime_error("Type mismatch: Not an Integer");
        return integer_;
    }

    std::string GetAsVarchar() const {
        if (type_ != TypeId::VARCHAR) throw std::runtime_error("Type mismatch: Not a Varchar");
        return varchar_;
    }

    // Serializes this specific runtime Value into a raw byte vector destination
    void Serialize(std::vector<uint8_t> &dest) const {
        if (type_ == TypeId::INTEGER) {
            uint8_t bytes[4];
            std::memcpy(bytes, &integer_, 4);
            dest.insert(dest.end(), bytes, bytes + 4);
        } else {
            // Pack length prefix followed by character sequence strings
            uint32_t len = static_cast<uint32_t>(varchar_.size());
            uint8_t len_bytes[4];
            std::memcpy(len_bytes, &len, 4);
            dest.insert(dest.end(), len_bytes, len_bytes + 4);
            dest.insert(dest.end(), varchar_.begin(), varchar_.end());
        }
    }

    // Deserializes a raw byte offset into a standalone Value instance
    static Value Deserialize(const uint8_t *src, TypeId type) {
        if (type == TypeId::INTEGER) {
            int32_t val;
            std::memcpy(&val, src, 4);
            return Value(val);
        } else {
            uint32_t len;
            std::memcpy(&len, src, 4);
            std::string str(reinterpret_cast<const char*>(src + 4), len);
            return Value(str);
        }
    }

private:
    TypeId type_;
    int32_t integer_;
    std::string varchar_;
};

} // namespace luminadb

#endif // LUMINADB_VALUE_H