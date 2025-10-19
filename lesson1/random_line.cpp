#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <tgaimage.h>

constexpr int WIDTH  = 64;
constexpr int HEIGHT = 64;

void line_attempt_5(int x0, int y0, int x1, int y1, TGAImage& image,
                    TGAColor color) {
    bool steep = false;
    if (std::abs(x0 - x1) < std::abs(y0 - y1)) {
        std::swap(x0, y0);
        std::swap(x1, y1);
        steep = true;
    }
    if (x0 > x1) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int dx = x1 - x0;
    int dy = y1 - y0;

    int derror2 = std::abs(dy) * 2;
    int error2  = 0;
    int y       = y0;
    for (int x = x0; x <= x1; x++) {
        if (steep) {
            image.set(y, x, color);
        } else {
            image.set(x, y, color);
        }
        error2 += derror2;
        if (error2 > dx) {
            y += (y1 > y0 ? 1 : -1);
            error2 -= (dx * 2);
        }
    }
}

int main(int argc, char* argv[]) {
    TGAImage framebuffer(WIDTH, HEIGHT, TGAImage::RGB);

    std::srand(std::time({}));
    for (int i = 0; i < (1 << 24); i++) {
        int ax = rand() % WIDTH, ay = rand() % HEIGHT;
        int bx = rand() % WIDTH, by = rand() % HEIGHT;
        line_attempt_5(ax, ay, bx, by, framebuffer,
                       {static_cast<uint8_t>(rand() % 255),
                        static_cast<uint8_t>(rand() % 255),
                        static_cast<uint8_t>(rand() % 255),
                        static_cast<uint8_t>(rand() % 255)});
    }

    framebuffer.write_tga_file("random_line_draw.tga");
    return 0;
}