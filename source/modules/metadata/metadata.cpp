#include "metadata.hpp"
#include "core/filesystem/file_handle.hpp"
#include "poket/audio_decoder.hpp"
#include "poket/wav.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstring>

namespace poket::music {
namespace {

using Bytes = std::vector<unsigned char>;
constexpr unsigned maxText = 300;
constexpr unsigned maxTagBytes = maxPictureBytes + 65536;

std::uint32_t integer(const unsigned char* data, unsigned length, unsigned shift = 8) {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < length; ++i) {
        if (shift == 7 && (data[i] & 128)) return UINT32_MAX;
        value = (value << shift) | data[i];
    }
    return value;
}

std::uint32_t little(const unsigned char* data) {
    return std::uint32_t(data[0]) | (std::uint32_t(data[1]) << 8) |
           (std::uint32_t(data[2]) << 16) | (std::uint32_t(data[3]) << 24);
}

std::string clean(std::string_view input) {
    std::string result;
    for (std::size_t offset = 0; offset < input.size() && result.size() < maxText;) {
        const unsigned first = static_cast<unsigned char>(input[offset]);
        if (!first) break;
        if (first < 0x20 || first == 0x7f) {
            result.push_back(' ');
            ++offset;
            continue;
        }
        const unsigned width = first < 0x80 ? 1 : (first >= 0xc2 && first <= 0xdf ? 2 :
                               (first >= 0xe0 && first <= 0xef ? 3 :
                               (first >= 0xf0 && first <= 0xf4 ? 4 : 0)));
        bool valid = width && offset + width <= input.size();
        for (unsigned i = 1; valid && i < width; ++i) {
            valid = (static_cast<unsigned char>(input[offset + i]) & 0xc0) == 0x80;
        }
        if (!valid) {
            result.push_back('?');
            ++offset;
        } else {
            if (result.size() + width > maxText) break;
            result.append(input.substr(offset, width));
            offset += width;
        }
    }
    while (!result.empty() && result.back() == ' ') result.pop_back();
    const auto first = result.find_first_not_of(' ');
    return first == result.npos ? std::string{} : result.substr(first);
}

void utf8(std::string& out, unsigned cp) {
    if (cp < 128) {
        out.push_back(static_cast<char>(cp));
    } else {
        if (cp >= 0x10000) {
            out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 63)));
        } else if (cp >= 0x800) {
            out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
        }
        out.push_back(static_cast<char>((cp < 0x800 ? 0xc0 : 0x80) |
                                       ((cp >> 6) & (cp < 0x800 ? 31 : 63))));
        out.push_back(static_cast<char>(0x80 | (cp & 63)));
    }
}

std::string decodeText(unsigned encoding, const unsigned char* data, std::size_t size) {
    if (encoding == 3) return clean({reinterpret_cast<const char*>(data), size});
    if (encoding > 3) return {};
    std::string output;
    if (encoding == 0) {
        for (std::size_t i = 0; i < size && data[i] && output.size() < maxText; ++i) {
            utf8(output, data[i]);
        }
        return clean(output);
    }
    const bool le = encoding == 1 && size >= 2 && data[0] == 0xff && data[1] == 0xfe;
    std::size_t offset = encoding == 1 && size >= 2 &&
        (le || (data[0] == 0xfe && data[1] == 0xff)) ? 2 : 0;
    const auto word = [&](std::size_t pos) {
        return (unsigned(data[pos + (le ? 1 : 0)]) << 8) | data[pos + (le ? 0 : 1)];
    };
    while (offset + 1 < size && output.size() < maxText) {
        unsigned cp = word(offset);
        offset += 2;
        if (!cp) break;
        if (cp >= 0xd800 && cp <= 0xdbff && offset + 1 < size &&
            word(offset) >= 0xdc00 && word(offset) <= 0xdfff) {
            cp = 0x10000 + ((cp - 0xd800) << 10) + (word(offset) - 0xdc00);
            offset += 2;
        } else if (cp >= 0xd800 && cp <= 0xdfff) {
            cp = 0xfffd;
        }
        utf8(output, cp);
    }
    return clean(output);
}

unsigned trackNumber(std::string_view text) {
    unsigned number = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') break;
        if (number > 999) return 0;
        number = number * 10 + (ch - '0');
    }
    return number;
}

void assign(Track& track, std::string_view id, std::string text) {
    if (text.empty()) return;
    if (id == "TIT2" || id == "TT2" || id == "INAM") track.title = std::move(text);
    else if (id == "TPE1" || id == "TP1" || id == "IART") track.artist = std::move(text);
    else if (id == "TALB" || id == "TAL" || id == "IPRD") track.album = std::move(text);
    else if (id == "TCON" || id == "TCO" || id == "IGNR") track.genre = std::move(text);
    else if (id == "TRCK" || id == "TRK" || id == "ITRK") track.number = trackNumber(text);
}

void deunsync(Bytes& bytes) {
    auto output = bytes.begin();
    for (auto input = bytes.begin(); input != bytes.end();) {
        const auto ch = *input++;
        *output++ = ch;
        if (ch == 0xff && input != bytes.end() && *input == 0) ++input;
    }
    bytes.erase(output, bytes.end());
}

Bytes apic(const unsigned char* data, std::size_t size, bool old, unsigned& type) {
    if (size < 6 || data[0] > 3) return {};
    const unsigned encoding = data[0];
    std::size_t pos = 4;
    if (!old) {
        const auto* end = std::find(data + 1, data + size, 0);
        if (end == data + size) return {};
        pos = end - data + 1;
    }
    if (pos >= size) return {};
    type = data[pos++];
    const unsigned step = encoding == 1 || encoding == 2 ? 2 : 1;
    for (; pos + step <= size; pos += step) {
        if (!data[pos] && (step == 1 || !data[pos + 1])) {
            pos += step;
            if (size - pos > maxPictureBytes) return {};
            return {data + pos, data + size};
        }
    }
    return {};
}

void id3(std::FILE* file, Track* track, Bytes* picture) {
    unsigned char header[10]{};
    if (std::fread(header, 1, sizeof(header), file) == sizeof(header) &&
        !std::memcmp(header, "ID3", 3) && header[3] >= 2 && header[3] <= 4 &&
        !(header[3] == 2 && (header[5] & 0x40))) {
        const unsigned version = header[3];
        const auto length = integer(header + 6, 4, 7);
        Bytes tag;
        if (length <= maxTagBytes) {
            tag.resize(length);
            if (std::fread(tag.data(), 1, length, file) != length) tag.clear();
        }
        if (version < 4 && (header[5] & 0x80)) deunsync(tag);
        std::size_t offset = 0;
        if (version >= 3 && (header[5] & 0x40) && tag.size() >= 4) {
            const auto extended = std::uint64_t(integer(tag.data(), 4, version == 4 ? 7 : 8)) +
                                  (version == 3 ? 4 : 0);
            offset = extended <= tag.size() ? static_cast<std::size_t>(extended) : tag.size();
        }
        const unsigned headerSize = version == 2 ? 6 : 10;
        unsigned chosen = 0;
        while (offset <= tag.size() && tag.size() - offset >= headerSize && tag[offset]) {
            const auto* frame = tag.data() + offset;
            const unsigned idSize = version == 2 ? 3 : 4;
            const std::string_view name(reinterpret_cast<const char*>(frame), idSize);
            const auto size = integer(frame + idSize, idSize, version == 4 ? 7 : 8);
            offset += headerSize;
            if (size > tag.size() - offset) break;
            const unsigned flags = version == 2 ? 0 : frame[9];
            const bool compressed = version == 3 ? (flags & 0xc0) : (flags & 0x0c);
            if (size && !compressed) {
                const auto* data = tag.data() + offset;
                unsigned used = size;
                Bytes decoded;
                if (version == 4 && ((header[5] & 0x80) || (flags & 2))) {
                    decoded.assign(data, data + size);
                    deunsync(decoded);
                    data = decoded.data();
                    used = decoded.size();
                }
                const unsigned prefix = version == 3 ? (flags & 0x20 ? 1 : 0) :
                    (version == 4 ? (flags & 0x40 ? 1 : 0) + (flags & 1 ? 4 : 0) : 0);
                if (used > prefix) {
                    data += prefix;
                    used -= prefix;
                    if (track && name[0] == 'T') {
                        assign(*track, name, decodeText(data[0], data + 1, used - 1));
                    }
                    if (picture && (name == "APIC" || name == "PIC") && chosen != 3) {
                        unsigned type = 0;
                        auto candidate = apic(data, used, name == "PIC", type);
                        if (!candidate.empty() && (picture->empty() || type == 3)) {
                            *picture = std::move(candidate);
                            chosen = type;
                        }
                    }
                }
            }
            offset += size;
        }
    }
    if (!track || std::fseek(file, -128, SEEK_END)) return;
    unsigned char tag[128];
    if (std::fread(tag, 1, sizeof(tag), file) != sizeof(tag) || std::memcmp(tag, "TAG", 3)) return;
    if (track->title.empty()) track->title = decodeText(0, tag + 3, 30);
    if (track->artist.empty()) track->artist = decodeText(0, tag + 33, 30);
    if (track->album.empty()) track->album = decodeText(0, tag + 63, 30);
    if (!track->number && !tag[125]) track->number = tag[126];
    if (track->genre.empty() && tag[127] < 126) track->genre = "ID3 genre " + std::to_string(tag[127]);
}

void riff(std::FILE* file, Track& track) {
    unsigned char header[12];
    if (std::fread(header, 1, sizeof(header), file) != sizeof(header) ||
        std::memcmp(header, "RIFF", 4) || std::memcmp(header + 8, "WAVE", 4)) return;
    const auto end = std::uint64_t{little(header + 4)} + 8;
    std::uint64_t boundary = end, pos = 12, resume = 0;
    for (unsigned i = 0; i < 1024 && pos + 8 <= end && pos <= LONG_MAX; ++i) {
        if (pos + 8 > boundary) {
            if (!resume) break;
            pos = resume;
            resume = 0;
            boundary = end;
            if (pos + 8 > end || pos > LONG_MAX) break;
        }
        unsigned char chunk[8];
        if (std::fseek(file, static_cast<long>(pos), SEEK_SET) ||
            std::fread(chunk, 1, sizeof(chunk), file) != sizeof(chunk)) break;
        const auto length = little(chunk + 4);
        const auto next = pos + 8 + length + (length & 1);
        if (next > boundary) break;
        if (resume && length && length <= 1024) {
            unsigned char text[1024];
            if (std::fread(text, 1, length, file) == length) {
                assign(track, {reinterpret_cast<const char*>(chunk), 4}, decodeText(0, text, length));
            }
        } else if (!resume && !std::memcmp(chunk, "LIST", 4) && length >= 4) {
            char kind[4];
            if (std::fread(kind, 1, 4, file) == 4 && !std::memcmp(kind, "INFO", 4)) {
                resume = next;
                boundary = pos + 8 + length;
                pos += 12;
                continue;
            }
        }
        pos = next;
    }
}

Bytes vorbisPicture(std::string_view input) {
    if (input.empty() || input.size() > (maxPictureBytes + 1024) * 4 / 3) return {};
    constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    Bytes bytes;
    unsigned value = 0, bits = 0;
    for (char ch : input) {
        if (ch == '=') break;
        const auto digit = alphabet.find(ch);
        if (digit == alphabet.npos) return {};
        value = (value << 6) | static_cast<unsigned>(digit);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            bytes.push_back(static_cast<unsigned char>(value >> bits));
        }
    }
    std::size_t offset = 4;
    for (unsigned i = 0; i < 2; ++i) {
        if (offset + 4 > bytes.size()) return {};
        const auto length = integer(bytes.data() + offset, 4);
        if (length > bytes.size() - offset - 4) return {};
        offset += 4 + length;
    }
    if (offset + 20 > bytes.size()) return {};
    const auto length = integer(bytes.data() + offset + 16, 4);
    offset += 20;
    if (length > maxPictureBytes || length != bytes.size() - offset) return {};
    bytes.erase(bytes.begin(), bytes.begin() + offset);
    return bytes;
}

} // namespace

void readTrackMetadata(Track& track) {
    const auto format = trackFormat(track.path);
    std::unique_ptr<AudioDecoder> decoder;
    switch (format) {
        case TrackFormat::Wav: decoder = std::make_unique<WavReader>(); break;
        case TrackFormat::Mp3: decoder = makeMp3Decoder(); break;
        case TrackFormat::Vorbis: decoder = makeVorbisDecoder(); break;
        case TrackFormat::Unsupported: break;
    }
    if (decoder && decoder->open(track.path.c_str())) {
        track.duration = static_cast<unsigned>(decoder->frames() / decoder->rate());
        if (format == TrackFormat::Vorbis) {
            track.title = clean(decoder->comment("TITLE"));
            track.artist = clean(decoder->comment("ARTIST"));
            track.album = clean(decoder->comment("ALBUM"));
            track.genre = clean(decoder->comment("GENRE"));
            track.number = trackNumber(decoder->comment("TRACKNUMBER"));
        }
    }
    if (format == TrackFormat::Mp3 || format == TrackFormat::Wav) {
        auto file = openInput(track.path.c_str());
        if (file && format == TrackFormat::Mp3) id3(file.get(), &track, nullptr);
        if (file && format == TrackFormat::Wav) riff(file.get(), track);
    }
    if (track.title.empty()) {
        const auto name = fileName(track.path);
        track.title = clean(name.substr(0, name.find_last_of('.')));
    }
}

Bytes embeddedCover(const Track& track) {
    Bytes result;
    if (trackFormat(track.path) == TrackFormat::Mp3) {
        auto file = openInput(track.path.c_str());
        if (file) id3(file.get(), nullptr, &result);
    } else if (trackFormat(track.path) == TrackFormat::Vorbis) {
        auto decoder = makeVorbisDecoder();
        if (decoder && decoder->open(track.path.c_str())) {
            result = vorbisPicture(decoder->comment("METADATA_BLOCK_PICTURE"));
        }
    }
    return result;
}

} // namespace poket::music
