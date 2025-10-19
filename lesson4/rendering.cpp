#include "geometry.h"
#include "model.h"
#include "tgaimage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <vector>

#define ROTATE_FLLOW_Y

const TGAColor white = TGAColor(255, 255, 255, 255);
const TGAColor red   = TGAColor(255, 0, 0, 255);
const TGAColor green = TGAColor(0, 255, 0, 255);
const TGAColor blue  = TGAColor(0, 0, 255, 255);
const int width      = 800;
const int height     = 800;
using ZBuffer        = std::vector<double>;

vec3i world2screen(vec3f v) {
    return vec3i(static_cast<int>((v.x + 1.f) * width / 2.f),
                 static_cast<int>((v.y + 1.f) * height / 2.f),
                 static_cast<int>(v.z + 1.f) * 1000.0f);
}

vec3f word2screen_float(vec3f v) {
    return vec3f((v.x + 1.f) * width / 2.f, (v.y + 1.f) * height / 2.f,
                 (v.z + 1.f) * 255.f);
}

vec3f rot(vec3f v) {
    constexpr double a = M_PI / 4;
#ifdef ROTATE_FLLOW_Z
    mat<3, 3> Rz = {{{std::cos(a), -std::sin(a), 0},
                     {std::sin(a), std::cos(a), 0},
                     {0, 0, 1}}};
#endif

#ifdef ROTATE_FLLOW_Y
    mat<3, 3> Ry = {{{std::cos(a), 0, std::sin(a)},
                     {0, 1, 0},
                     {-std::sin(a), 0, std::cos(a)}}};
#endif

#ifdef ROTATE_FLLOW_X
    mat<3, 3> Rx = {{{1, 0, 0},
                     {0, std::cos(a), -std::sin(a)},
                     {0, std::sin(a), std::cos(a)}}};
#endif
    return Ry * v;
}

vec3f barycentric(vec3i A, vec3i B, vec3i C, vec3i P) {
    vec3f u = cross(vec3f(C.x - A.x, B.x - A.x, A.x - P.x),
                    vec3f(C.y - A.y, B.y - A.y, A.y - P.y));
    if (std::abs(u.z) < 1) {
        return vec3f(-1, 1, 1);
    }
    return vec3f(1.f - (u.x + u.y) / u.z, u.y / u.z, u.x / u.z);
}

vec3f barycentric_float(vec3f A, vec3f B, vec3f C, vec3f P) {
    vec3f u = cross(vec3f(C.x - A.x, B.x - A.x, A.x - P.x),
                    vec3f(C.y - A.y, B.y - A.y, A.y - P.y));
    if (std::abs(u.z) < 1) {
        return vec3f(-1, 1, 1);
    }
    return vec3f(1.f - (u.x + u.y) / u.z, u.y / u.z, u.x / u.z);
}

void triangle(std::array<vec3i, 3> pts, std::vector<double>& zBuffer,
              TGAImage& image, TGAColor color) {
    vec2i bboxmin(std::numeric_limits<int>::max(),
                  std::numeric_limits<int>::max());
    vec2i bboxmax(std::numeric_limits<int>::min(),
                  std::numeric_limits<int>::min());

    vec2i clamp(image.get_width() - 1, image.get_height() - 1);
    // 一个包围三角形的矩形盒子
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            bboxmin[j] = std::max(0, std::min(bboxmin[j], pts[i][j]));
            bboxmax[j] = std::min(clamp[j], std::max(bboxmax[j], pts[i][j]));
        }
    }
    std::cout << "bboxmin=[" << bboxmin[0] << ", " << bboxmin[1] << "]"
              << std::endl;
    std::cout << "bboxmax=[" << bboxmax[0] << ", " << bboxmax[1] << "]"
              << std::endl;

    vec3i P;
    for (P.x = bboxmin.x; P.x <= bboxmax.x; P.x++) {
        for (P.y = bboxmin.y; P.y <= bboxmax.y; P.y++) {
            // std::cout << "current: P=[" << P.x << ", " << P.y << "]"
            //           << std::endl;
            vec3f bc_screen = barycentric(pts[0], pts[1], pts[2], P);
            if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
                continue;

            P.z = 0;
            // 计算重心坐标：重心坐标（α, β, γ）表示点 P 相对于三角形 ABC
            // 的位置，满足 α + β + γ = 1 且 α, β, γ ≥ 0。使用点 P 的 x 和 y
            // 坐标，通过二维投影计算重心坐标。 插值 z 值：一旦得到重心坐标，点
            // P 的 z 值可以通过线性插值计算：z_p = α * z_a + β * z_b + γ *
            // z_c。
            for (int i = 0; i < 3; i++) {
                P.z += static_cast<int>(pts[i][2] * bc_screen[i]);
            }
            // std::cout << bc_screen[0] << ", " << bc_screen[1] << ", "
            //           << bc_screen[2] << std::endl;
            // std::cout << "For point [" << P.x << ", " << P.y << "], depth is"
            //           << P.z << std::endl;
            if (zBuffer[int(P.x + P.y * width)] < P.z) {
                zBuffer[int(P.x + P.y * width)] = P.z;
                image.set(static_cast<int>(P.x), static_cast<int>(P.y), color);
            }
        }
    }
}

void triangle_float(std::array<vec3f, 3> pts, std::vector<double>& zBuffer,
                    TGAImage& image, TGAColor color) {
    vec2i bboxmin(std::numeric_limits<int>::max(),
                  std::numeric_limits<int>::max());
    vec2i bboxmax(std::numeric_limits<int>::min(),
                  std::numeric_limits<int>::min());

    vec2i clamp(image.get_width() - 1, image.get_height() - 1);
    // 一个包围三角形的矩形盒子
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            bboxmin[j] =
                std::max(0, std::min(bboxmin[j], static_cast<int>(pts[i][j])));
            bboxmax[j] = std::min(
                clamp[j], std::max(bboxmax[j], static_cast<int>(pts[i][j])));
        }
    }
    std::cout << "bboxmin=[" << bboxmin[0] << ", " << bboxmin[1] << "]"
              << std::endl;
    std::cout << "bboxmax=[" << bboxmax[0] << ", " << bboxmax[1] << "]"
              << std::endl;

    vec3f P;
    for (P.x = bboxmin.x; P.x <= bboxmax.x; P.x += 1.0f) {
        for (P.y = bboxmin.y; P.y <= bboxmax.y; P.y += 1.0f) {
            // std::cout << "current: P=[" << P.x << ", " << P.y << "]"
            //           << std::endl;
            vec3f bc_screen = barycentric_float(pts[0], pts[1], pts[2], P);
            if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
                continue;

            P.z = 0;
            // 计算重心坐标：重心坐标（α, β, γ）表示点 P 相对于三角形 ABC
            // 的位置，满足 α + β + γ = 1 且 α, β, γ ≥ 0。使用点 P 的 x 和 y
            // 坐标，通过二维投影计算重心坐标。 插值 z 值：一旦得到重心坐标，点
            // P 的 z 值可以通过线性插值计算：z_p = α * z_a + β * z_b + γ *
            // z_c。
            for (int i = 0; i < 3; i++) {
                P.z += pts[i][2] * bc_screen[i];
            }
            // std::cout << bc_screen[0] << ", " << bc_screen[1] << ", "
            //           << bc_screen[2] << std::endl;
            // std::cout << "For point [" << P.x << ", " << P.y << "], depth is"
            //           << P.z << std::endl;
            if (zBuffer[int(P.x + P.y * width)] < P.z) {
                zBuffer[int(P.x + P.y * width)] = P.z;
                image.set(static_cast<int>(P.x), static_cast<int>(P.y), color);
            }
        }
    }
}

void lambert_lighting(vec3f light_dir, Model& model, TGAImage& image,
                      ZBuffer& zBuffer) {
    for (size_t i = 0; i < model.nfaces(); i++) {
        vec3f world_coords[3];
        std::array<vec3i, 3> pts;
        for (size_t j = 0; j < 3; j++) {
            vec3f v         = model.vert(i, j);
            pts[j]          = {static_cast<int>((v.x + 1.f) * width / 2.f),
                               static_cast<int>((v.y + 1.f) * height / 2.f),
                               static_cast<int>(v.z * 1000)};
            world_coords[j] = v;
        }
        vec3f n = cross(world_coords[2] - world_coords[0],
                        world_coords[1] - world_coords[0]);
        n.normalize();
        double intensity = dot(n, light_dir);
        if (intensity > 0) {
            triangle(pts, zBuffer, image,
                     TGAColor(static_cast<uint8_t>(intensity * 255),
                              static_cast<uint8_t>(intensity * 255),
                              static_cast<uint8_t>(intensity * 255)));
        }
    }
}

void lambert_lighting_float(vec3f light_dir, Model& model, TGAImage& image,
                            ZBuffer& zBuffer) {
    for (size_t i = 0; i < model.nfaces(); i++) {
        vec3f world_coords[3];
        std::array<vec3f, 3> pts;
        for (size_t j = 0; j < 3; j++) {
            vec3f v         = model.vert(i, j);
            pts[j]          = word2screen_float(rot(v));
            world_coords[j] = v;
        }
        vec3f n = cross(world_coords[2] - world_coords[0],
                        world_coords[1] - world_coords[0]);
        n.normalize();
        double intensity = dot(n, light_dir);
        if (intensity > 0) {
            triangle_float(pts, zBuffer, image,
                           TGAColor(static_cast<uint8_t>(intensity * 255),
                                    static_cast<uint8_t>(intensity * 255),
                                    static_cast<uint8_t>(intensity * 255)));
        }
    }
}

void triangle_textured(std::array<vec3i, 3> pts, std::array<vec2f, 3> uvs,
                       std::vector<double>& zBuffer, TGAImage& image,
                       Model model, double intensity) {
    vec2i bboxmin(std::numeric_limits<int>::max(),
                  std::numeric_limits<int>::max());
    vec2i bboxmax(std::numeric_limits<int>::min(),
                  std::numeric_limits<int>::min());

    vec2i clamp(image.get_width() - 1, image.get_height() - 1);
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            bboxmin[j] = std::max(0, std::min(bboxmin[j], pts[i][j]));
            bboxmax[j] = std::min(clamp[j], std::max(bboxmax[j], pts[i][j]));
        }
    }

    std::cout << "bboxmin=[" << bboxmin[0] << ", " << bboxmin[1] << "]"
              << std::endl;
    std::cout << "bboxmax=[" << bboxmax[0] << ", " << bboxmax[1] << "]"
              << std::endl;

    vec3i P;
    for (P.x = bboxmin.x; P.x <= bboxmax.x; P.x++) {
        for (P.y = bboxmin.y; P.y <= bboxmax.y; P.y++) {
            // std::cout << "current: P=[" << P.x << ", " << P.y << "]"
            //           << std::endl;
            vec3f bc_screen = barycentric(pts[0], pts[1], pts[2], P);
            if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
                continue;

            P.z = 0;
            for (int i = 0; i < 3; i++) {
                P.z += static_cast<int>(pts[i][2] * bc_screen[i]);
            }
            if (zBuffer[int(P.x + P.y * width)] < P.z) {
                zBuffer[int(P.x + P.y * width)] = P.z;
                vec2f uv{0, 0};
                // UV 的坐标值也需要按照重心坐标来进行计算
                for (int i = 0; i < 3; i++) {
                    uv.x += uvs[i].x * bc_screen[i];
                    uv.y += uvs[i].y * bc_screen[i];
                }
                TGAColor color = model.diffuse(uv);
                color          = color * intensity;
                image.set(static_cast<int>(P.x), static_cast<int>(P.y), color);
            }
        }
    }
}

void triangle_textured_float(std::array<vec3f, 3> pts, std::array<vec2f, 3> uvs,
                             std::vector<double>& zBuffer, TGAImage& image,
                             Model model, double intensity) {
    vec2i bboxmin(std::numeric_limits<int>::max(),
                  std::numeric_limits<int>::max());
    vec2i bboxmax(std::numeric_limits<int>::min(),
                  std::numeric_limits<int>::min());

    vec2i clamp(image.get_width() - 1, image.get_height() - 1);
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            bboxmin[j] =
                std::max(0, std::min(bboxmin[j], static_cast<int>(pts[i][j])));
            bboxmax[j] = std::min(
                clamp[j], std::max(bboxmax[j], static_cast<int>(pts[i][j])));
        }
    }

    // std::cout << "bboxmin=[" << bboxmin[0] << ", " << bboxmin[1] << "]"
    //           << std::endl;
    // std::cout << "bboxmax=[" << bboxmax[0] << ", " << bboxmax[1] << "]"
    //           << std::endl;

    vec3f P;
    for (P.x = bboxmin.x; P.x <= bboxmax.x; P.x += 1.0f) {
        for (P.y = bboxmin.y; P.y <= bboxmax.y; P.y += 1.0f) {
            // std::cout << "current: P=[" << P.x << ", " << P.y << "]"
            //           << std::endl;
            vec3f bc_screen = barycentric_float(pts[0], pts[1], pts[2], P);
            if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
                continue;

            P.z = 0.f;
            for (int i = 0; i < 3; i++) {
                P.z += pts[i][2] * bc_screen[i];
            }
            if (zBuffer[int(P.x + P.y * width)] < P.z) {
                zBuffer[int(P.x + P.y * width)] = P.z;
                vec2f uv{0, 0};
                // UV 的坐标值也需要按照重心坐标来进行计算
                for (int i = 0; i < 3; i++) {
                    uv.x += uvs[i].x * bc_screen[i];
                    uv.y += uvs[i].y * bc_screen[i];
                }
                TGAColor color = model.diffuse(uv);
                color          = color * intensity;
                image.set(static_cast<int>(P.x), static_cast<int>(P.y), color);
            }
        }
    }
}

void lambert_textured_lighting(vec3f light_dir, Model& model, TGAImage& image,
                               ZBuffer& zBuffer) {
    for (size_t i = 0; i < model.nfaces(); i++) {
        std::cout << "Loop for mode face " << i << std::endl;
        std::array<vec3f, 3> screen_coords;
        std::array<vec3f, 3> world_coords;
        std::array<vec2f, 3> uv_coords;

        for (int j = 0; j < 3; j++) {
            vec3f vert       = model.vert(i, j);
            screen_coords[j] = word2screen_float(rot(vert));
            world_coords[j]  = vert;
            uv_coords[j]     = model.uv(i, j);
        }

        vec3f n = cross(world_coords[2] - world_coords[0],
                        world_coords[1] - world_coords[0]);
        n.normalize();
        double intensity = dot(n, light_dir);

        if (intensity > 0) {
            triangle_textured_float(screen_coords, uv_coords, zBuffer, image,
                                    model, intensity);
        }
    }
}

int main(int argc, char* argv[]) {
    // 需要加载纹理
    Model model("./obj/african_head.obj", true, false, false);
    TGAImage image(width, height, TGAImage::RGB);
    vec3f light_dir{0, 0, -1};
    ZBuffer zBuffer(width * height, std::numeric_limits<int>::min());

    // lambert_textured_lighting(light_dir, model, image, zBuffer);
    lambert_lighting_float(light_dir, model, image, zBuffer);
    image.write_tga_file("lesson4_african_head_I.tga");
    return 0;
}