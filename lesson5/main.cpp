#include "geometry.h"
#include "model.h"
#include "tgaimage.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

static const int width  = 800;
static const int height = 800;
static const int depth  = 255;
using ZBuffer           = std::vector<double>;

static const vec3f light_dir = vec3f(0.f, 0.f, -3.f).normalize();
// up 和 eye 不能平行
static const vec3f eye(0.f, 0.f, 3.f);
static const vec3f center(0.f, 0.f, 0.f);
static const vec3f up(0.f, 1.f, 0.f);

mat4 viewport(int x, int y, int w, int h) {
    mat4 m  = mat4::identity();
    m[0][3] = x + w / 2.f;
    m[1][3] = y + h / 2.f;
    m[2][3] = depth / 2.f;

    m[0][0] = w / 2.f;
    m[1][1] = h / 2.f;
    m[2][2] = depth / 2.f;

    return m;
}

mat4 projection() {
    mat4 matrix  = mat4::identity();
    matrix[3][2] = -1.f / (eye - center).norm();
    return matrix;
}

mat4 lookat(vec3f m_eye, vec3f m_center, vec3f m_up) {
    vec3f z  = (m_eye - m_center).normalize();
    vec3f x  = cross(m_up, z).normalize();
    vec3f y  = cross(z, x).normalize();
    mat4 res = mat4::identity();
    mat4 Tr  = mat4::identity();
    for (size_t i = 0; i < 3; i++) {
        res[0][i] = x[i];
        res[1][i] = y[i];
        res[2][i] = z[i];
        Tr[i][3]  = -m_center[i];
    }

    return res * Tr;
}

vec3f barycentric_float(vec3f A, vec3f B, vec3f C, vec3f P) {
    vec3f u = cross(vec3f(C.x - A.x, B.x - A.x, A.x - P.x),
                    vec3f(C.y - A.y, B.y - A.y, A.y - P.y));
    if (std::abs(u.z) < 1) {
        return vec3f(-1, 1, 1);
    }
    return vec3f(1.f - (u.x + u.y) / u.z, u.y / u.z, u.x / u.z);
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

void lambert_lighting_float(vec3f light_dir, Model& model, TGAImage& image,
                            ZBuffer& zBuffer) {
    mat4 model_view = lookat(eye, center, up);
    mat4 proj       = projection();
    mat4 view_port =
        viewport(width / 8, height / 8, width * 3 / 4, height * 3 / 4);

    for (size_t i = 0; i < model.nfaces(); i++) {
        std::array<vec3f, 3> world_coords;
        std::array<vec3f, 3> screen_coords;
        for (size_t j = 0; j < 3; j++) {
            vec3f v          = model.vert(i, j);
            screen_coords[j] = embed<3>(view_port * proj * model_view *
                                        embed<4>(world_coords[j]));
            world_coords[j]  = v;
        }
        vec3f n = cross(world_coords[2] - world_coords[0],
                        world_coords[1] - world_coords[0]);
        n.normalize();
        double intensity = dot(n, light_dir);
        if (intensity > 0) {
            triangle_float(screen_coords, zBuffer, image,
                           TGAColor(static_cast<uint8_t>(intensity * 255),
                                    static_cast<uint8_t>(intensity * 255),
                                    static_cast<uint8_t>(intensity * 255)));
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

    mat4 model_view = lookat(eye, center, up);
    mat4 proj       = projection();
    mat4 view_port =
        viewport(width / 8, height / 8, width * 3 / 4, height * 3 / 4);
    for (size_t i = 0; i < model.nfaces(); i++) {
        std::array<vec3f, 3> screen_coords;
        std::array<vec3f, 3> world_coords;
        std::array<vec2f, 3> uv_coords;

        for (int j = 0; j < 3; j++) {
            vec3f vert      = model.vert(i, j);
            world_coords[j] = vert;
            uv_coords[j]    = model.uv(i, j);
        }

        vec3f n = cross(world_coords[2] - world_coords[0],
                        world_coords[1] - world_coords[0]);
        n.normalize();

        double identity = std::max<double>(0.0f, dot(n, light_dir));

        for (int j = 0; j < 3; j++) {
            screen_coords[j] = embed<3>(view_port * proj * model_view *
                                        embed<4>(world_coords[j]));
        }

        triangle_textured_float(screen_coords, uv_coords, zBuffer, image, model,
                                identity);
    }
}

int main(int argc, char* argv[]) {
    Model model("./obj/diablo3_pose.obj", true, false, false);
    TGAImage image(width, height, TGAImage::RGB);
    ZBuffer zBuffer(width * height, std::numeric_limits<int>::min());

    lambert_textured_lighting(light_dir, model, image, zBuffer);
    image.write_tga_file("lesson5_diablo3_pose.tga");

    return 0;
}