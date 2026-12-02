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

#include "wire_encoder.h"

#include <cstdio>
#include <cstring>
#include <utility>

namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr uint32_t UTF8_ONE_BYTE_MAX = 0x7FU;
constexpr uint32_t UTF8_THREE_BYTE_MIN = 0x800U;
constexpr uint32_t UTF8_FOUR_BYTE_MIN = 0x10000U;
constexpr uint32_t UTF8_FOUR_BYTE_MAX = 0x10FFFFU;
constexpr uint32_t UTF8_SURROGATE_MIN = 0xD800U;
constexpr uint32_t UTF8_SURROGATE_MAX = 0xDFFFU;

bool IsContinuation(uint8_t byte)
{
    return (byte & 0xC0U) == 0x80U;
}

bool DecodeUtf8CodePoint(const uint8_t *data, size_t len, size_t &index)
{
    const uint8_t first = data[index];
    if (first <= UTF8_ONE_BYTE_MAX) {
        ++index;
        return true;
    }
    size_t extra = 0U;
    uint32_t codePoint = 0U;
    if (first >= 0xC2U && first <= 0xDFU) {
        extra = 1U;
        codePoint = first & 0x1FU;
    } else if (first >= 0xE0U && first <= 0xEFU) {
        extra = 2U;
        codePoint = first & 0x0FU;
    } else if (first >= 0xF0U && first <= 0xF4U) {
        extra = 3U;
        codePoint = first & 0x07U;
    } else {
        return false;
    }
    if (index + extra >= len) {
        return false;
    }
    for (size_t i = 1U; i <= extra; ++i) {
        const uint8_t byte = data[index + i];
        if (!IsContinuation(byte)) {
            return false;
        }
        codePoint = (codePoint << 6U) | (byte & 0x3FU);
    }
    if (extra == 2U && codePoint < UTF8_THREE_BYTE_MIN) {
        return false;
    }
    if (extra == 3U && codePoint < UTF8_FOUR_BYTE_MIN) {
        return false;
    }
    if (codePoint > UTF8_FOUR_BYTE_MAX) {
        return false;
    }
    if (codePoint >= UTF8_SURROGATE_MIN && codePoint <= UTF8_SURROGATE_MAX) {
        return false;
    }
    index += extra + 1U;
    return true;
}

bool ContainsNul(const std::string &text)
{
    return text.find('\0') != std::string::npos;
}

void AppendHexEscape(std::string &out, uint8_t byte)
{
    static const char hexDigits[] = "0123456789abcdef";
    out += "\\u00";
    out.push_back(hexDigits[(byte >> 4U) & 0x0FU]);
    out.push_back(hexDigits[byte & 0x0FU]);
}

void AppendJsonEscaped(std::string &out, const std::string &text)
{
    out.push_back('"');
    for (size_t i = 0U; i < text.size(); ++i) {
        const uint8_t byte = static_cast<uint8_t>(text[i]);
        switch (byte) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (byte < 0x20U) {
                    AppendHexEscape(out, byte);
                } else {
                    out.push_back(static_cast<char>(byte));
                }
                break;
        }
    }
    out.push_back('"');
}

bool IsControlTypeAllowed(uint32_t type)
{
    return type == NOTIFY_OPEN_CTRL_RESULT || type == OPEN_MIC || type == CLOSE_MIC ||
        type == MIC_CLOSED || type == NOTIFY_OPEN_MIC_RESULT || type == NOTIFY_CLOSE_MIC_RESULT;
}

void CopyPayloadLittleEndian(const uint8_t *pcm, size_t len, std::vector<uint8_t> &out)
{
    out.assign(pcm, pcm + len);
#if defined(__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    for (size_t i = 0U; i + 1U < out.size(); i += 2U) {
        std::swap(out[i], out[i + 1U]);
    }
#endif
}
} // namespace

size_t WireEncoder::ComputeFrameBytes(int32_t sampleRate, int32_t channels, int32_t frameMs)
{
    if (sampleRate <= 0 || channels <= 0 || frameMs <= 0) {
        return 0U;
    }
    const uint64_t total = static_cast<uint64_t>(sampleRate) * static_cast<uint64_t>(frameMs) /
        1000U * static_cast<uint64_t>(channels) * 2U;
    if (total == 0U || total > static_cast<uint64_t>(MAX_FRAME_BYTES)) {
        return 0U;
    }
    return static_cast<size_t>(total);
}

bool WireEncoder::IsValidUtf8(const uint8_t *data, size_t len)
{
    if (data == nullptr && len != 0U) {
        return false;
    }
    size_t index = 0U;
    while (index < len) {
        if (!DecodeUtf8CodePoint(data, len, index)) {
            return false;
        }
    }
    return true;
}

int32_t WireEncoder::EncodeFrame(const uint8_t *pcm, size_t len, int64_t ptsUs, uint32_t seq,
    std::vector<uint8_t> &outPayload, std::string &outExt) const
{
    outPayload.clear();
    outExt.clear();
    if (pcm == nullptr || len == 0U || (len % 2U) != 0U) {
        return WIRE_ERR_PARAM;
    }
    if (len > MAX_FRAME_BYTES) {
        return WIRE_ERR_TOO_LONG;
    }
    if (ptsUs <= 0) {
        return WIRE_ERR_PARAM;
    }

    const std::string pts = std::to_string(ptsUs);
    std::string inner;
    inner.reserve(256U);
    inner += "{\"meta_data_type\":";
    inner += std::to_string(AVTRANS_DATA_META_TYPE_AUDIO);
    inner += ",\"meta_timestamp\":";
    inner += pts;
    inner += ",\"meta_frame_number\":";
    inner += std::to_string(seq);
    inner += ",\"meta_timestamp_string\":\"";
    inner += pts;
    inner += "\",\"meta_timestamp_special\":\"";
    inner += pts;
    inner += "\"}";

    std::string ext;
    ext.reserve(inner.size() + 96U);
    ext += "{\"avtrans_data_meta_type\":";
    ext += std::to_string(AVTRANS_DATA_META_TYPE_AUDIO);
    ext += ",\"avtrans_data_param\":";
    AppendJsonEscaped(ext, inner);
    ext.push_back('}');
    if (ext.size() > MAX_EXT_BYTES) {
        return WIRE_ERR_TOO_LONG;
    }

    CopyPayloadLittleEndian(pcm, len, outPayload);
    outExt = std::move(ext);
    return WIRE_OK;
}

int32_t WireEncoder::EncodeControl(uint32_t type, const std::string &contentJson,
    const std::string &dstDevId, std::string &out) const
{
    out.clear();
    if (!IsControlTypeAllowed(type) || contentJson.empty() || dstDevId.empty()) {
        return WIRE_ERR_PARAM;
    }
    if (dstDevId.size() > MAX_DST_DEV_ID_BYTES) {
        return WIRE_ERR_PARAM;
    }
    if (ContainsNul(contentJson) || ContainsNul(dstDevId)) {
        return WIRE_ERR_PARAM;
    }
    if (!IsValidUtf8(reinterpret_cast<const uint8_t *>(contentJson.data()), contentJson.size()) ||
        !IsValidUtf8(reinterpret_cast<const uint8_t *>(dstDevId.data()), dstDevId.size())) {
        return WIRE_ERR_ENCODING;
    }

    std::string encoded;
    encoded.reserve(contentJson.size() + dstDevId.size() + 64U);
    encoded += "{\"type\":";
    encoded += std::to_string(type);
    encoded += ",\"content\":";
    AppendJsonEscaped(encoded, contentJson);
    encoded += ",\"dstDevId\":";
    AppendJsonEscaped(encoded, dstDevId);
    encoded.push_back('}');
    if (encoded.size() > MAX_CONTROL_BYTES) {
        return WIRE_ERR_TOO_LONG;
    }

    out = std::move(encoded);
    return WIRE_OK;
}
} // namespace DistributedHardware
} // namespace OHOS