#include "geometry.h"
#include "tgaimage.h"
#include <algorithm>
#include <cstdlib>

const TGAColor white = TGAColor(255, 255, 255, 255);
const TGAColor red   = TGAColor(255, 0, 0, 255);
const TGAColor green = TGAColor(0, 255, 0, 255);
const int width      = 800;
const int height     = 800;

vec3f barycentric(vec2i* pts, vec2i P) {
    vec3f u = cross(
        vec3f(pts[2][0] - pts[0][0], pts[1][0] - pts[0][0], pts[0][0] - P[0]),
        vec3f(pts[2][1] - pts[0][1], pts[1][1] - pts[0][1], pts[0][1] - P[1]));

    if (std::abs(u[2]) < 1)
        return vec3f(-1, 1, 1);
    return vec3f(1.0f - (u.x + u.y) / u.z, u.y / u.z, u.x / u.z);
}

void triangle(vec2i* pts, TGAImage& image, TGAColor color) {
    vec2i bboxmin(image.get_width() - 1, image.get_height() - 1);
    vec2i bboxmax(0, 0);
    vec2i clamp(image.get_width() - 1, image.get_height() - 1);

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            bboxmin[j] = std::max(0, std::min(bboxmin[j], pts[i][j]));
            bboxmax[j] = std::min(clamp[j], std::max(bboxmax[j], pts[i][j]));
        }
    }
    vec2i P;
    for (P.x = bboxmin.x; P.x <= bboxmax.x; P.x++) {
        for (P.y = bboxmin.y; P.y <= bboxmax.y; P.y++) {
            vec3f bc_screen = barycentric(pts, P);
            if (bc_screen.x < 0 || bc_screen.y < 0 || bc_screen.z < 0)
                continue;
            image.set(P.x, P.y, color);
        }
    }
}

int main(int argc, char* argv[]) {
    TGAImage image(width, height, TGAImage::RGB);
    vec2i t0{40, 40};
    vec2i t1{60, 260};
    vec2i t2{500, 500};
    vec2i pts[3] = {{40, 40}, {60, 260}, {500, 500}};

    triangle(pts, image, red);
    image.write_tga_file("barycentric.tga");
    return 0;
}