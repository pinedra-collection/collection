#pragma once

#include "gog_assets.h"
#include <memory>

namespace gog {

inline void perspective(float far) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustumf(-.04f, .04f, -.03f, .03f, .05f, far);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

struct Model {
    struct Vertex {
        float x, y, z, u, v;
        uint8_t r, g, b;
    };

    using Mesh = std::map<int, std::vector<Vertex>>;
    std::vector<Texture> textures;
    Mesh batches;
    std::map<std::string, Mesh> scenery;
    float radius = 1;

    Model(Archive &a, const std::string &name) {
        const auto obj = a[name + "_hob"];
        const auto mat = a[name + "_hmt"];
        const size_t table = mat.u32(4);
        const auto count = mat.u32(table);

        if (count > 256)
            throw std::runtime_error("Invalid material count");

        textures.resize(count);
        for (size_t t = 0; t < count; ++t) {
            textures[t].material(mat, table + 4 + t * 52);
            if (name.ends_with("/1ky")) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            }
        }

        if (name.ends_with("/opkg")) {
            for (size_t i = 0; i < obj.u16(0); ++i) {
                const auto offset = 8 + 116*i;
                read_mesh(obj, mat, obj.u32(offset + 24), scenery[obj.name(offset)]);
            }
        } else {
            read_mesh(obj, mat, obj.u32(32), batches);
        }
    }

    void read_mesh(Bytes obj, Bytes mat, size_t lod, Mesh &mesh) {
        if (!lod)
            return;

        const auto parts = obj.u16(lod + 2);
        size_t cursor = lod + 4;
        for (int i = 0; i < parts; ++i) {
            size_t part;
            do {
                part = obj.u32(cursor);
                cursor += 4;
            } while (!part);

            const size_t verts = obj.u32(part + 36);
            const size_t group = obj.u32(part + 32);
            size_t face = obj.u32(group + 8);

            for (size_t j = 0; j < obj.u32(group + 12); ++j) {
                unsigned flags = obj.u32(face);
                unsigned layout = obj.u32(face + 4);
                unsigned bytes = ((layout >> 24) & 63) * 4;
                if (bytes < 20)
                    throw std::runtime_error("Invalid PC face size");

                auto f = obj.slice(face, bytes);
                face += bytes;
                const auto n = flags & 8 ? 4 : 3;
                const int colors = flags & 32 ? (flags & 16 ? n : 1) : 0;
                const size_t color = 20 + (layout & 0x2000 ? 8 : 0);
                const size_t uv = color + colors * 4;
                const auto material = 8 + f.u16(10) * 36;
                const int tex = (flags & 4) && (mat.u16(material) & 1) ? mat.u16(material + 2) : -1;
                Vertex vertices[4]{};

                if (tex >= int(textures.size()))
                    throw std::runtime_error("Invalid PC material index");

                for (int k = 0; k < n; ++k) {
                    const auto p = verts + f.u16(12 + k * 2) * 8;
                    auto &v = vertices[k];
                    v.x = obj.get<int16_t>(p);
                    v.y = -obj.get<int16_t>(p + 2);
                    v.z = -obj.get<int16_t>(p + 4);
                    radius = std::max(radius, std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z));

                    if (tex >= 0) {
                        v.u = f.get<int16_t>(uv + k * 4) / 4096.f;
                        v.v = f.get<int16_t>(uv + k * 4 + 2) / 4096.f;
                    }

                    auto c = color + (colors > 1 ? 4 * k : 0);
                    v.r = colors ? f.u8(c) : 255;
                    v.g = colors ? f.u8(c + 1) : 255;
                    v.b = colors ? f.u8(c + 2) : 255;
                }

                auto &batch = mesh[tex];
                batch.insert(batch.end(), vertices, vertices + 3);
                if (n == 4)
                    batch.insert(batch.end(), {vertices[0], vertices[2], vertices[3]});
            }
        }
    }

    void ship(float yaw, float roll, bool flying) {
        perspective(30);
        glClear(GL_DEPTH_BUFFER_BIT);
        glTranslatef(0, flying ? -.48f : -.05f, flying ? -4.4f : -2.35f);
        glRotatef(roll, 0, 0, 1);
        glRotatef(flying ? 13 : 28, 1, 0, 0);
        glRotatef(yaw, 0, 1, 0);
        glScalef(1 / radius, 1 / radius, 1 / radius);
        draw();
    }

    void draw() {
        draw(batches);
    }

    void draw(const Mesh &mesh) {
        glAlphaFunc(GL_GREATER, .25f);
        glEnable(GL_ALPHA_TEST);

        for (const auto &[index, vertices] : mesh) {
            if (index >= 0)
                textures[index].bind(true);
            else
                glDisable(GL_TEXTURE_2D);

            glBegin(GL_TRIANGLES);
            for (const auto &v : vertices) {
                glColor4ub(v.r, v.g, v.b, 255);
                glTexCoord2f(v.u, v.v);
                glVertex3f(v.x, v.y, v.z);
            }
            glEnd();
        }

        glDisable(GL_ALPHA_TEST);
    }
};

}
