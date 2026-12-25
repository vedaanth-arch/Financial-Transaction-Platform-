// Render all macOS icon scales from one vector drawing using FLTK's image tools.
#include <FL/Fl_SVG_Image.H>
#include <FL/Fl_PNG_Image.H>
#include <string>

int main() {
    for (int points : {16, 32, 128, 256, 512}) {
        for (int scale : {1, 2}) {
            Fl_SVG_Image image("packaging/AnchorPay.svg");
            if (image.fail()) return 1;
            image.resize(points * scale, points * scale);
            const auto size = std::to_string(points);
            const auto file = "build/AnchorPay.iconset/icon_" + size + "x" + size
                            + (scale == 2 ? "@2x.png" : ".png");
            if (fl_write_png(file.c_str(), &image) != 0) return 1;
        }
    }
}
