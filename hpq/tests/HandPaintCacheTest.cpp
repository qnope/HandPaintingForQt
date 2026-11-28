#include "MakeDevice.h"

#include <hpq/HandPaintDevice.h>
#include <hpq/PaintCache.h>
#include <hpq/Theme.h>
#include <hpq/Themes.h>

#include <gtest/gtest.h>

#include <QImage>
#include <QPainter>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace {

const QSize SceneSize(240, 180);
const QColor LineColor(0x20, 0x40, 0x80);
const QColor FillColor(0xc0, 0x40, 0x40);
const QColor BandColor(0x9c, 0xcb, 0xe4);
// A part of the scene that cuts through its shapes.
const QRect Part(60, 30, 90, 80);
// The side, in pixels, of a square whose wash is too large to be kept.
constexpr int LargeSide = 1100;
// Frames in a drawing, and drawings of frames of another width, that make far more than the
// cache keeps of what is no longer drawn.
constexpr int FrameCount = 8;
constexpr int ResizeCount = 200;

struct NamedTheme {
    std::string name;
    hpq::Theme theme;
};

// One theme for each medium, with and without hachures.
std::vector<NamedTheme> themes() {
    return {{"sketch", hpq::sketch_theme(hpq::FillStyle::Solid)},
            {"sketch with hachures", hpq::sketch_theme(hpq::FillStyle::Hachure)},
            {"slate", hpq::slate_theme(hpq::FillStyle::Solid)},
            {"slate with hachures", hpq::slate_theme(hpq::FillStyle::Hachure)},
            {"China ink", hpq::china_ink_theme(hpq::FillStyle::Solid)},
            {"watercolor", hpq::watercolor_theme(hpq::FillStyle::Solid)},
            {"watercolor with hachures", hpq::watercolor_theme(hpq::FillStyle::Hachure)}};
}

// Lines of several widths, plain and dashed, an outlined fill, a frame, a band and a curve.
void draw_scene(QPainter &painter) {
    painter.setPen(QPen(LineColor, 1.0));
    painter.drawLine(QLineF(10, 12, 220, 12));
    painter.setPen(QPen(LineColor, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(QLineF(10, 24, 220, 30));
    painter.setPen(QPen(LineColor, 2.0, Qt::DashLine));
    painter.drawLine(QLineF(10, 40, 220, 40));

    painter.setPen(QPen(LineColor, 2.0));
    painter.setBrush(FillColor);
    painter.drawRect(QRectF(20, 55, 90, 50));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(125, 55, 90, 50));

    painter.setPen(Qt::NoPen);
    painter.setBrush(BandColor);
    painter.drawRect(QRectF(20, 115, 195, 18));

    painter.setPen(QPen(LineColor, 1.5));
    painter.setBrush(FillColor);
    painter.drawEllipse(QRectF(40, 140, 80, 30));
    QPainterPath curve(QPointF(140, 165));
    curve.cubicTo(QPointF(160, 130), QPointF(190, 180), QPointF(215, 145));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(curve);
}

// An image for a device of `device_pixel_ratio` that shows `size` logical pixels of white paper.
QImage paper(const QSize &size, double device_pixel_ratio) {
    QImage image(size * device_pixel_ratio, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(device_pixel_ratio);
    image.fill(Qt::white);
    return image;
}

// The scene drawn by hand on a device of `device_pixel_ratio`, through `clip` when it is not
// empty.
QImage drawn_scene(const hpq::Theme &theme, hpq::PaintCache *cache, double device_pixel_ratio,
                   const QRect &clip = QRect()) {
    QImage image = paper(SceneSize, device_pixel_ratio);
    QPainter target(&image);
    if (!clip.isEmpty()) {
        target.setClipRect(clip);
    }
    const auto device = hpq::test::make_device(target, theme, cache);
    QPainter painter(device.get());
    draw_scene(painter);
    painter.end();
    target.end();
    return image;
}

}  // namespace

TEST(HandPaintCacheTest, DrawingWithACacheIsTheSameAsWithout) {
    for (const NamedTheme &named : themes()) {
        for (const double ratio : {1.0, 2.0}) {
            SCOPED_TRACE(named.name + " at " + std::to_string(ratio));
            hpq::PaintCache cache;

            const QImage without = drawn_scene(named.theme, nullptr, ratio);
            const QImage first = drawn_scene(named.theme, &cache, ratio);
            const QImage again = drawn_scene(named.theme, &cache, ratio);

            EXPECT_NE(without, paper(SceneSize, ratio));
            EXPECT_EQ(without, first);
            EXPECT_EQ(without, again);
        }
    }
}

TEST(HandPaintCacheTest, AShapeDrawnAgainIsNotMadeRoughAgain) {
    for (const NamedTheme &named : themes()) {
        SCOPED_TRACE(named.name);
        hpq::PaintCache cache;

        drawn_scene(named.theme, &cache, 2.0);
        const std::size_t made_by_first_drawing = cache.made_count();
        drawn_scene(named.theme, &cache, 2.0);

        EXPECT_GT(made_by_first_drawing, 0u);
        EXPECT_EQ(cache.made_count(), made_by_first_drawing);
        EXPECT_GT(cache.byte_count(), 0u);
    }
}

// Nothing of a drawing is kept for the next one: the same scene drawn by another hand is
// another drawing.
TEST(HandPaintCacheTest, WithoutACacheEveryDrawingMakesItsShapes) {
    const hpq::Theme theme = hpq::sketch_theme();
    hpq::Theme other_hand = theme;
    other_hand.rough_options.seed = theme.rough_options.seed + 1;

    const QImage first = drawn_scene(theme, nullptr, 1.0);
    const QImage second = drawn_scene(other_hand, nullptr, 1.0);

    EXPECT_NE(first, second);
    EXPECT_EQ(second, drawn_scene(other_hand, nullptr, 1.0));
}

// The end of a painter ends a drawing, which is when the cache forgets: a window that is
// resized draws new shapes at every repaint, and the cache does not keep them all.
TEST(HandPaintCacheTest, ShapesThatAreNoLongerDrawnAreForgotten) {
    const hpq::Theme theme = hpq::sketch_theme();
    hpq::PaintCache cache;
    // A column of frames `width` wide, and one frame that every drawing draws.
    const auto draw_frames = [&](double width) {
        QImage image = paper(SceneSize, 1.0);
        QPainter target(&image);
        hpq::HandPaintDevice device(target, theme, cache);
        QPainter painter(&device);
        painter.setPen(QPen(LineColor, 2.0));
        painter.setBrush(FillColor);
        for (int row = 0; row < FrameCount; ++row) {
            painter.drawRect(QRectF(10, 8 * row, width, 6));
        }
        painter.drawEllipse(QRectF(150, 100, 60, 40));
    };

    draw_frames(100.0);
    const std::size_t made_by_one_drawing = cache.made_count();
    const std::size_t kept_for_one_drawing = cache.byte_count();
    std::size_t most_kept = 0;
    for (int step = 1; step <= ResizeCount; ++step) {
        draw_frames(100.0 + 0.25 * step);
        most_kept = std::max(most_kept, cache.byte_count());
    }
    // The frames change at each drawing, the ellipse is made once.
    EXPECT_LT(cache.made_count(), (ResizeCount + 1) * made_by_one_drawing);
    EXPECT_GT(cache.made_count(), ResizeCount * made_by_one_drawing / 2);
    // Far less is kept than all the drawings made.
    EXPECT_LT(most_kept, ResizeCount * kept_for_one_drawing / 4);

    // The first frames were forgotten: they are made again.
    const std::size_t made_before = cache.made_count();
    draw_frames(100.0);
    EXPECT_GT(cache.made_count(), made_before);
}

// A wide line is kept as an area for one device and as a stroke for another, and a wash has
// the pixels of its device: one cache serves both.
TEST(HandPaintCacheTest, OneCacheServesDevicesOfSeveralPixelRatios) {
    for (const NamedTheme &named : themes()) {
        SCOPED_TRACE(named.name);
        hpq::PaintCache cache;

        for (const double ratio : {1.0, 2.0, 1.0, 1.5, 2.0}) {
            SCOPED_TRACE(ratio);
            EXPECT_EQ(drawn_scene(named.theme, &cache, ratio), drawn_scene(named.theme, nullptr, ratio));
        }
    }
}

// What is kept was made for the whole shape: a painter that paints a part of it, then another
// that paints all of it, draw what they draw without a cache.
TEST(HandPaintCacheTest, DrawingThroughAClipIsTheSameAsWithout) {
    for (const NamedTheme &named : themes()) {
        for (const double ratio : {1.0, 2.0}) {
            SCOPED_TRACE(named.name + " at " + std::to_string(ratio));
            hpq::PaintCache cache;

            const QImage part = drawn_scene(named.theme, &cache, ratio, Part);
            const QImage whole = drawn_scene(named.theme, &cache, ratio);

            EXPECT_EQ(part, drawn_scene(named.theme, nullptr, ratio, Part));
            EXPECT_EQ(whole, drawn_scene(named.theme, nullptr, ratio));
        }
    }
}

// The wash of a very large area is not kept: it is made for what the painter paints, as it is
// without a cache.
TEST(HandPaintCacheTest, AWashTooLargeToBeKeptIsDrawnTheSame) {
    const hpq::Theme theme = hpq::watercolor_theme();
    hpq::PaintCache cache;
    const auto drawn = [&](hpq::PaintCache *used_cache) {
        QImage image = paper(QSize(LargeSide, LargeSide), 1.0);
        QPainter target(&image);
        const auto device = hpq::test::make_device(target, theme, used_cache);
        QPainter painter(device.get());
        painter.setPen(Qt::NoPen);
        painter.setBrush(BandColor);
        painter.drawRect(QRectF(10, 10, LargeSide - 20, LargeSide - 20));
        painter.end();
        target.end();
        return image;
    };

    const QImage without = drawn(nullptr);
    const QImage with = drawn(&cache);

    EXPECT_NE(without, paper(QSize(LargeSide, LargeSide), 1.0));
    EXPECT_EQ(without, with);
    EXPECT_LT(cache.byte_count(), hpq::PaintCache::largest_kept_wash());
}
