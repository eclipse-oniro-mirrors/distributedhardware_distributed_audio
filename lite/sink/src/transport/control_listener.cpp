/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "control_listener.h"

#include "wire_encoder.h"

namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr size_t MAX_NESTING_DEPTH = 64U;
constexpr uint32_t UNICODE_MAX = 0x10FFFFU;
constexpr uint32_t SURROGATE_HIGH_MIN = 0xD800U;
constexpr uint32_t SURROGATE_HIGH_MAX = 0xDBFFU;
constexpr uint32_t SURROGATE_LOW_MIN = 0xDC00U;
constexpr uint32_t SURROGATE_LOW_MAX = 0xDFFFU;
constexpr uint32_t UTF8_THREE_BYTE_LIMIT = 0x800U;
constexpr uint32_t UTF8_FOUR_BYTE_LIMIT = 0x10000U;
constexpr uint32_t UTF8_SIX_BITS = 0x3FU;
constexpr uint32_t UTF8_THREE_BYTE_BASE = 0xE0U;
constexpr uint32_t UTF8_FOUR_BYTE_BASE = 0xF0U;
constexpr uint32_t UTF8_CONTINUATION_BASE = 0x80U;
constexpr int32_t HEX_LETTER_BASE = 10;

int32_t HexValue(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + HEX_LETTER_BASE;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + HEX_LETTER_BASE;
    }
    return -1;
}

void AppendUtf8(std::string &out, uint32_t codePoint)
{
    if (codePoint < 0x80U) {
        out.push_back(static_cast<char>(codePoint));
    } else if (codePoint < UTF8_THREE_BYTE_LIMIT) {
        out.push_back(static_cast<char>(0xC0U | (codePoint >> 6U)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | (codePoint & UTF8_SIX_BITS)));
    } else if (codePoint < UTF8_FOUR_BYTE_LIMIT) {
        out.push_back(static_cast<char>(UTF8_THREE_BYTE_BASE | (codePoint >> 12U)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | ((codePoint >> 6U) & UTF8_SIX_BITS)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | (codePoint & UTF8_SIX_BITS)));
    } else {
        out.push_back(static_cast<char>(UTF8_FOUR_BYTE_BASE | (codePoint >> 18U)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | ((codePoint >> 12U) & UTF8_SIX_BITS)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | ((codePoint >> 6U) & UTF8_SIX_BITS)));
        out.push_back(static_cast<char>(UTF8_CONTINUATION_BASE | (codePoint & UTF8_SIX_BITS)));
    }
}

class JsonReader {
public:
    JsonReader(const uint8_t *data, size_t len) : data_(reinterpret_cast<const char *>(data)), len_(len) {}

    bool ReadControl(ControlMessage &out)
    {
        SkipWhitespace();
        if (!Consume('{')) {
            return false;
        }
        bool hasType = false;
        bool hasContent = false;
        bool hasDst = false;
        SkipWhitespace();
        if (Peek() == '}') {
            return false;
        }
        while (pos_ < len_) {
            std::string key;
            if (!ReadString(key)) {
                return false;
            }
            SkipWhitespace();
            if (!Consume(':')) {
                return false;
            }
            SkipWhitespace();
            if (!ReadMember(key, out, hasType, hasContent, hasDst)) {
                return false;
            }
            SkipWhitespace();
            if (Peek() == '}') {
                ++pos_;
                break;
            }
            if (!Consume(',')) {
                return false;
            }
            SkipWhitespace();
        }
        SkipWhitespace();
        if (pos_ != len_) {
            return false;
        }
        return hasType && hasContent && hasDst && !out.content.empty() && !out.dstDevId.empty();
    }

private:
    bool ReadMember(const std::string &key, ControlMessage &out, bool &hasType, bool &hasContent,
        bool &hasDst)
    {
        if (key == "type") {
            if (hasType || !ReadUint32(out.type)) {
                return false;
            }
            hasType = true;
        } else if (key == "content") {
            if (hasContent || !ReadString(out.content)) {
                return false;
            }
            hasContent = true;
        } else if (key == "dstDevId") {
            if (hasDst || !ReadString(out.dstDevId)) {
                return false;
            }
            hasDst = true;
        } else if (!SkipValue(0U)) {
            return false;
        }
        return true;
    }

    char Peek() const
    {
        return pos_ < len_ ? data_[pos_] : '\0';
    }

    void SkipWhitespace()
    {
        while (pos_ < len_) {
            const char ch = data_[pos_];
            if (ch != ' ' && ch != '\t' && ch != '\n' && ch != '\r') {
                break;
            }
            ++pos_;
        }
    }

    bool Consume(char expected)
    {
        if (pos_ >= len_ || data_[pos_] != expected) {
            return false;
        }
        ++pos_;
        return true;
    }

    bool ReadHex4(uint32_t &value)
    {
        if (pos_ + 4U > len_) {
            return false;
        }
        value = 0U;
        for (size_t i = 0U; i < 4U; ++i) {
            const int32_t digit = HexValue(data_[pos_ + i]);
            if (digit < 0) {
                return false;
            }
            value = (value << 4U) | static_cast<uint32_t>(digit);
        }
        pos_ += 4U;
        return true;
    }

    bool ReadString(std::string &out)
    {
        if (!Consume('"')) {
            return false;
        }
        while (pos_ < len_) {
            const uint8_t byte = static_cast<uint8_t>(data_[pos_]);
            if (byte == static_cast<uint8_t>('"')) {
                ++pos_;
                return true;
            }
            if (byte < 0x20U) {
                return false;
            }
            if (byte != static_cast<uint8_t>('\\')) {
                out.push_back(static_cast<char>(byte));
                ++pos_;
                continue;
            }
            ++pos_;
            if (pos_ >= len_) {
                return false;
            }
            if (!HandleEscape(out, data_[pos_++])) {
                return false;
            }
        }
        return false;
    }

    bool HandleEscape(std::string &out, char escape)
    {
        switch (escape) {
            case '"':
                out.push_back('"');
                return true;
            case '\\':
                out.push_back('\\');
                return true;
            case '/':
                out.push_back('/');
                return true;
            case 'b':
                out.push_back('\b');
                return true;
            case 'f':
                out.push_back('\f');
                return true;
            case 'n':
                out.push_back('\n');
                return true;
            case 'r':
                out.push_back('\r');
                return true;
            case 't':
                out.push_back('\t');
                return true;
            case 'u':
                return ReadUnicodeEscape(out);
            default:
                return false;
        }
    }

    bool ReadUnicodeEscape(std::string &out)
    {
        uint32_t codePoint = 0U;
        if (!ReadHex4(codePoint)) {
            return false;
        }
        if (codePoint >= SURROGATE_HIGH_MIN && codePoint <= SURROGATE_HIGH_MAX) {
            uint32_t low = 0U;
            if (!ReadSurrogateLow(low)) {
                return false;
            }
            codePoint = UTF8_FOUR_BYTE_LIMIT + ((codePoint - SURROGATE_HIGH_MIN) << 10U) +
                (low - SURROGATE_LOW_MIN);
        } else if (codePoint >= SURROGATE_LOW_MIN && codePoint <= SURROGATE_LOW_MAX) {
            return false;
        }
        if (codePoint > UNICODE_MAX) {
            return false;
        }
        AppendUtf8(out, codePoint);
        return true;
    }

    bool ReadSurrogateLow(uint32_t &low)
    {
        if (pos_ + 2U > len_ || data_[pos_] != '\\' || data_[pos_ + 1U] != 'u') {
            return false;
        }
        pos_ += 2U;
        if (!ReadHex4(low) || low < SURROGATE_LOW_MIN || low > SURROGATE_LOW_MAX) {
            return false;
        }
        return true;
    }

    bool ReadUint32(uint32_t &value)
    {
        if (pos_ >= len_ || data_[pos_] < '0' || data_[pos_] > '9') {
            return false;
        }
        uint64_t result = 0U;
        while (pos_ < len_ && data_[pos_] >= '0' && data_[pos_] <= '9') {
            result = result * 10U + static_cast<uint64_t>(data_[pos_] - '0');
            if (result > 0xFFFFFFFFULL) {
                return false;
            }
            ++pos_;
        }
        value = static_cast<uint32_t>(result);
        return true;
    }

    bool SkipLiteral(const char *literal)
    {
        size_t index = 0U;
        while (literal[index] != '\0') {
            if (pos_ >= len_ || data_[pos_] != literal[index]) {
                return false;
            }
            ++pos_;
            ++index;
        }
        return true;
    }

    bool SkipObject(size_t depth)
    {
        ++pos_;
        SkipWhitespace();
        if (Peek() == '}') {
            ++pos_;
            return true;
        }
        while (pos_ < len_) {
            std::string key;
            if (!ReadString(key)) {
                return false;
            }
            SkipWhitespace();
            if (!Consume(':')) {
                return false;
            }
            if (!SkipValue(depth + 1U)) {
                return false;
            }
            SkipWhitespace();
            if (Peek() == '}') {
                ++pos_;
                return true;
            }
            if (!Consume(',')) {
                return false;
            }
            SkipWhitespace();
        }
        return false;
    }

    bool SkipArray(size_t depth)
    {
        ++pos_;
        SkipWhitespace();
        if (Peek() == ']') {
            ++pos_;
            return true;
        }
        while (pos_ < len_) {
            if (!SkipValue(depth + 1U)) {
                return false;
            }
            SkipWhitespace();
            if (Peek() == ']') {
                ++pos_;
                return true;
            }
            if (!Consume(',')) {
                return false;
            }
            SkipWhitespace();
        }
        return false;
    }

    bool SkipDigits()
    {
        if (pos_ >= len_ || data_[pos_] < '0' || data_[pos_] > '9') {
            return false;
        }
        while (pos_ < len_ && data_[pos_] >= '0' && data_[pos_] <= '9') {
            ++pos_;
        }
        return true;
    }

    bool SkipFraction()
    {
        if (Peek() != '.') {
            return true;
        }
        ++pos_;
        return SkipDigits();
    }

    bool SkipExponent()
    {
        if (Peek() != 'e' && Peek() != 'E') {
            return true;
        }
        ++pos_;
        if (Peek() == '+' || Peek() == '-') {
            ++pos_;
        }
        return SkipDigits();
    }

    bool SkipNumber()
    {
        if (Peek() == '-') {
            ++pos_;
        }
        if (!SkipDigits()) {
            return false;
        }
        if (!SkipFraction()) {
            return false;
        }
        return SkipExponent();
    }

    bool SkipValue(size_t depth)
    {
        if (depth > MAX_NESTING_DEPTH) {
            return false;
        }
        SkipWhitespace();
        const char ch = Peek();
        if (ch == '"') {
            std::string ignored;
            return ReadString(ignored);
        }
        if (ch == '{') {
            return SkipObject(depth);
        }
        if (ch == '[') {
            return SkipArray(depth);
        }
        if (ch == 't') {
            return SkipLiteral("true");
        }
        if (ch == 'f') {
            return SkipLiteral("false");
        }
        if (ch == 'n') {
            return SkipLiteral("null");
        }
        return SkipNumber();
    }

    const char *data_ = nullptr;
    size_t len_ = 0U;
    size_t pos_ = 0U;
};
} // namespace

bool ParseControlMessage(const uint8_t *data, size_t len, ControlMessage &out)
{
    out = ControlMessage();
    if (data == nullptr || len == 0U || len > MAX_CONTROL_BYTES) {
        return false;
    }
    if (!WireEncoder::IsValidUtf8(data, len)) {
        return false;
    }
    JsonReader reader(data, len);
    return reader.ReadControl(out);
}
} // namespace DistributedHardware
} // namespace OHOS
