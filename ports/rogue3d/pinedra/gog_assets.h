#pragma once

#include <SDL.h>
#include <SDL_image.h>
#include "pinedra_gl.h"
#include "options.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace gog {

struct Bytes {
    const uint8_t *p;
    size_t size;

    Bytes slice(size_t offset, size_t length) const {
        if (offset > size || length > size - offset)
            throw std::runtime_error("Truncated PC resource");

        return {p + offset, length};
    }

    template<class T> T get(size_t offset) const {
        T result;
        memcpy(&result, slice(offset, sizeof result).p, sizeof result);
        return result;
    }

    uint8_t u8(size_t off) const { return get<uint8_t>(off); }
    uint16_t u16(size_t off) const { return get<uint16_t>(off); }
    uint32_t u32(size_t off) const { return get<uint32_t>(off); }

    std::string name(size_t off, size_t limit = 16) const {
        const auto start = reinterpret_cast<const char *>(slice(off, limit).p);
        std::string s(start, strnlen(start, limit));

        for (char &c : s)
            if (c >= 'A' && c <= 'Z')
                c += 'a' - 'A';

        return s;
    }
};

inline std::vector<uint8_t> read_file(const char *file, int limit) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    const auto size = input.tellg();

    if (size <= 0 || size > limit)
        throw std::runtime_error(std::string("Missing or invalid file ") + file);

    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    input.seekg(0);

    if (!input.read(reinterpret_cast<char *>(bytes.data()), size))
        throw std::runtime_error(std::string("Read failed for ") + file);

    return bytes;
}

struct Archive {
    std::vector<uint8_t> content = read_file("DATA.DAT", 40 << 20);
    std::map<std::string, Bytes> files;
    std::array<std::string, 225> strings;

    Archive() {
        auto header = read_file("DATA.HDR", 4096);
        Bytes h{header.data(), header.size()};
        Bytes d{content.data(), content.size()};

        if (h.size % 32)
            throw std::runtime_error("Invalid PC archive header");

        for (size_t j = 0; j < h.size; j += 32) {
            const size_t base = h.u32(j + 28);
            auto table = d.slice(base + d.u32(base), d.u32(base + 4));
            std::vector<std::pair<std::string, size_t>> folders{{h.name(j), table.size}};

            for (size_t i = 0; i < table.size; i += 32) {
                while (!folders.empty() && i >= folders.back().second)
                    folders.pop_back();

                if (folders.empty())
                    throw std::runtime_error("Invalid PC directory");

                auto path = folders.back().first + "/" + table.name(i + 16);

                if (table.u16(i + 12) & 128) {
                    const auto end = i + table.u16(i + 14);

                    if (end <= i || end % 32 || end > folders.back().second)
                        throw std::runtime_error("Invalid PC directory range");

                    folders.emplace_back(path, end);
                } else {
                    auto body = d.slice(base + table.u32(i), table.u32(i + 4));

                    if (!files.emplace(path, body).second)
                        throw std::runtime_error("Duplicate PC asset " + path);
                }
            }
        }

        if (files.size() != 835)
            throw std::runtime_error("Unexpected PC release");

        load_english((*this)["front_txt"]);
    }

    void load_english(Bytes text) {
        const size_t start = text.u32(4);
        const size_t end = text.u32(8);
        if (text.u16(0) < 2 || text.u16(2) != strings.size() || end <= start)
            throw std::runtime_error("Invalid PC language table");

        const auto bank = text.slice(start, end - start);
        size_t first = bank.size;
        for (size_t i = 0; i < strings.size(); ++i)
            first = std::min<size_t>(first, bank.u16(2*i));

        if (first < 2*strings.size() || first == bank.size)
            throw std::runtime_error("Invalid PC text offset");

        // The text stream spans all English entries. Each byte is relative to the preceding encoded byte.
        std::string plain(bank.size - first, '\0');
        uint8_t previous = 0xf5;
        for (size_t i = first; i < bank.size; ++i) {
            const auto byte = bank.u8(i);
            plain[i - first] = byte ^ previous;
            previous = byte;
        }

        for (size_t i = 0; i < strings.size(); ++i) {
            const size_t pos = bank.u16(2*i) - first;
            if (pos >= plain.size() || plain[pos] != '\\')
                throw std::runtime_error("Invalid PC text entry");

            const auto stop = plain.find('\0', pos);
            const auto split = plain.find('\\', pos + 1);
            if (stop == std::string::npos || split >= stop)
                throw std::runtime_error("Invalid PC text label");

            strings[i] = plain.substr(split + 1, stop - split - 1);
        }
    }

    Bytes operator[](const std::string &key) const {
        auto it = files.find("data/" + key);

        if (it == files.end())
            it = files.find("data2/" + key);

        if (it == files.end())
            throw std::runtime_error("Missing PC asset " + key);

        return it->second;
    }
};

struct Texture {
    GLuint id = 0;
    int mode = -1;

    Texture() = default;
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&other) noexcept : id(other.id), mode(other.mode) { other.id = 0; }
    ~Texture() { if (id) glDeleteTextures(1, &id); }

    void bind(bool scene = false) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, id);
        auto opt = mister::options.load();
        int filter = scene ? (opt.filter ? 3 : int(opt.mipmaps)) : 0;

        if (mode == filter)
            return;

        constexpr int filters[] = {GL_LINEAR, GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_LINEAR, GL_NEAREST};
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filters[filter]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter == 3 ? GL_NEAREST : GL_LINEAR);
        mode = filter;
    }

    void upload(int w, int h, const void *pixels, bool scene = false) {
        if (!id)
            glGenTextures(1, &id);

        bind(scene);

        for (auto param : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
            glTexParameteri(GL_TEXTURE_2D, param, scene ? GL_REPEAT : GL_CLAMP_TO_EDGE);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    }

    void jpeg(Bytes b) {
        auto image = IMG_LoadTyped_RW(SDL_RWFromConstMem(b.p, b.size), 1, "JPG");

        if (!image)
            throw std::runtime_error(std::string("JPEG decode failed ") + IMG_GetError());

        auto rgba = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(image);

        if (!rgba)
            throw std::runtime_error(SDL_GetError());

        upload(rgba->w, rgba->h, rgba->pixels);
        SDL_FreeSurface(rgba);
    }

    void indexed(Bytes b) {
        int w = b.u16(4), h = b.u16(6);

        if (b.u16(0) != 0x8001 || !w || !h || w > 1024 || h > 1024)
            throw std::runtime_error("Invalid PC indexed bitmap");

        std::vector<uint32_t> pixels(w * h);
        for (int i = 0; i < w * h; ++i)
            pixels[i] = b.u32(12 + b.u8(1036 + i) * 4);

        upload(w, h, pixels.data());
    }

    void material(Bytes b, size_t off, bool sprite = false) {
        const size_t base = sprite ? off : 0;
        const size_t pix = base + b.u32(off);
        const size_t pal = base + b.u32(off + 32);
        const int w = b.u16(off + 40);
        const int h = b.u16(off + 42);
        const int format = b.u16(off + 46);
        const int kind = format & 15;

        if (!w || !h || w > 1024 || h > 1024)
            throw std::runtime_error("Invalid PC texture");

        std::vector<uint32_t> out(w * h);

        for (int i = 0; i < w * h; i++) {
            const auto nibble = [&] { return (b.u8(pix + i / 2) >> ((i & 1) ? 0 : 4)) & 15; };
            unsigned color = 0xffffff, alpha = 255;

            if (kind == 0 || kind == 1 || kind == 3) {
                const bool rgba = kind == 3 && (format & 0x8000);
                const auto p = kind == 3 ? pix + i * (rgba ? 4 : 3)
                                         : pal + 3 * (kind ? b.u8(pix + i) : nibble());
                color = b.u16(p) | (b.u8(p + 2) << 16);
                if (rgba)
                    alpha = b.u8(p + 3);
            } else if (kind == 4 || kind == 5) {
                const auto v = b.u8(pix + (sprite && kind == 5 ? i * 2 : kind == 5 ? i : i / 2));
                if (sprite && kind == 4 && (format & 0x8000)) {
                    const auto ia = b.u8(pix + i);
                    color = (ia >> 4) * 0x111111;
                    alpha = (ia & 15) * 17;
                } else if (sprite && kind == 5) {
                    color = v * 0x010101;
                    alpha = b.u8(pix + i * 2 + 1);
                } else if (sprite && kind == 4) {
                    alpha = nibble() * 17;
                } else {
                    color = kind == 5 ? v * 0x010101 : nibble() * 0x111111;
                }
            } else {
                throw std::runtime_error("Unsupported PC material " + std::to_string(kind));
            }

            out[i] = color | (alpha << 24);
        }

        upload(w, h, out.data(), !sprite);
    }
};

inline void tint(unsigned rgb, uint8_t a = 255) {
    glColor4ub(rgb >> 16, rgb >> 8, rgb, a);
}

inline void quad(float x, float y, float w, float h, float u = 0, float v = 0, float du = 1, float dv = 1) {
    glTexCoord2f(u, v);
    glVertex2f(x, y);
    glTexCoord2f(u + du, v);
    glVertex2f(x + w, y);
    glTexCoord2f(u + du, v + dv);
    glVertex2f(x + w, y + h);
    glTexCoord2f(u, v + dv);
    glVertex2f(x, y + h);
}

struct Font {
    Texture atlas;
    int widths[54]{};

    explicit Font(Archive &a) {
        const auto b = a["fonts/italic35"];
        std::vector<uint32_t> pixels(512 * 256, 0x00ffffff);

        for (int i = 0; i < 54; ++i) {
            for (int y = 0; y < 35; ++y) {
                for (int x = 0; x < 28; ++x) {
                    const auto v = b.u8(12 + (35 * i + y) * 14 + x / 2);
                    unsigned alpha = ((v >> (x & 1 ? 0 : 4)) & 15) * 17;
                    pixels[(40 * (i / 16) + y) * 512 + 32 * (i % 16) + x] |= alpha << 24;

                    if (alpha >= 34)
                        widths[i] = std::max(widths[i], x + 1);
                }
            }
        }

        atlas.upload(512, 256, pixels.data());
    }

    static int glyph(unsigned char c) {
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        if (c >= 'A' && c <= 'Y')
            return c - 'A';
        if (c >= '0' && c <= '9')
            return 25 + c - '0';

        // The italic35 atlas places Z between the quotation mark and comma.
        constexpr char special[] = ";:_'/&\"Z,!?-<>{}\xc4\xd6\xdc";
        const auto p = c ? std::strchr(special, c) : nullptr;
        return p ? 35 + int(p - special) : -1;
    }

    float width(const std::string &s) const {
        float total = 0;
        for (char c : s) {
            int i = glyph(c);
            total += i < 0 ? 11 : widths[i];
        }
        return total;
    }

    void line(const std::string &s, float x, float y, float scale, unsigned color, float limit = 584) {
        float span = width(s);
        scale = std::min(scale, limit / std::max(1.f, span));
        x -= span * scale * .5f;
        atlas.bind();
        tint(color);
        glBegin(GL_QUADS);

        for (char c : s) {
            int i = glyph(c);

            if (i < 0) {
                x += 11 * scale;
                continue;
            }

            quad(x, y, 28 * scale, 35 * scale, (32 * (i % 16)) / 512.f, (40 * (i / 16)) / 256.f,
                 28 / 512.f, 35 / 256.f);
            x += widths[i] * scale;
        }

        glEnd();
    }
};

}
