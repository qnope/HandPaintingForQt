#include "ArrowCalls.h"
#include "RecordingPaintDevice.h"
#include "StyleRendering.h"

#include <hpq/HandPaintStyle.h>
#include <hpq/Themes.h>

#include <gtest/gtest.h>

#include <QImage>
#include <QPainter>
#include <QPen>
#include <QRect>
#include <QStyleOption>

#include <algorithm>
#include <vector>

namespace {

using hpq::test::Arrow;
using hpq::test::DrawCall;

const QRect ArrowRect(10, 10, 20, 20);

QStyleOption arrow_option() {
    QStyleOption option;
    option.rect = ArrowRect;
    option.palette = hpq::sketch_theme().palette;
    option.state = QStyle::State_Enabled;
    return option;
}

std::vector<DrawCall> draw_arrow(QStyle::PrimitiveElement arrow) {
    hpq::HandPaintStyle style(hpq::sketch_theme());
    const QStyleOption option = arrow_option();

    hpq::test::RecordingPaintDevice device;
    {
        QPainter painter(&device);
        style.drawPrimitive(arrow, &option, &painter);
    }
    return device.engine().calls();
}

// The arrow that the style draws for `arrow`: two lines and nothing else.
Arrow drawn_arrow(QStyle::PrimitiveElement arrow) {
    const std::vector<DrawCall> calls = draw_arrow(arrow);
    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(calls.size(), 2u);
    const std::vector<Arrow> arrows = hpq::test::arrows(calls);
    EXPECT_EQ(arrows.size(), 1u);
    return arrows.size() == 1 ? arrows.front() : Arrow();
}

// Two lines in the ButtonText color, inside the rectangle, that meet at a tip on the side of
// `direction`.
void expect_open_arrow(const Arrow &arrow, Arrow::Direction direction) {
    EXPECT_EQ(arrow.direction, direction);
    EXPECT_EQ(arrow.pen.color(), hpq::sketch_theme().palette.color(QPalette::ButtonText));
    EXPECT_EQ(arrow.pen.style(), Qt::SolidLine);
    for (const QPointF &point : {arrow.tip, arrow.first_end, arrow.second_end}) {
        EXPECT_TRUE(QRectF(ArrowRect).contains(point)) << point.x() << ", " << point.y();
    }
}

}  // namespace

TEST(ArrowTest, UpArrowIsTwoLinesThatMeetAtATipPointingUp) {
    expect_open_arrow(drawn_arrow(QStyle::PE_IndicatorArrowUp), Arrow::Direction::Up);
}

TEST(ArrowTest, DownArrowIsTwoLinesThatMeetAtATipPointingDown) {
    expect_open_arrow(drawn_arrow(QStyle::PE_IndicatorArrowDown), Arrow::Direction::Down);
}

TEST(ArrowTest, LeftArrowIsTwoLinesThatMeetAtATipPointingLeft) {
    expect_open_arrow(drawn_arrow(QStyle::PE_IndicatorArrowLeft), Arrow::Direction::Left);
}

TEST(ArrowTest, RightArrowIsTwoLinesThatMeetAtATipPointingRight) {
    expect_open_arrow(drawn_arrow(QStyle::PE_IndicatorArrowRight), Arrow::Direction::Right);
}

// An arrow is not filled: nothing joins its two ends.
TEST(ArrowTest, ArrowIsNotFilled) {
    for (const DrawCall &call : draw_arrow(QStyle::PE_IndicatorArrowDown)) {
        EXPECT_FALSE(call.is_fill());
        EXPECT_EQ(call.path.elementCount(), 2);
    }
}

// In the middle of its rectangle, as wide as half of it, and half as long as it is wide: its
// two lines meet at a right angle.
TEST(ArrowTest, ArrowIsAnOpenVInTheMiddleOfItsRectangle) {
    const Arrow arrow = drawn_arrow(QStyle::PE_IndicatorArrowDown);

    EXPECT_EQ(arrow.tip, QPointF(20, 22.5));
    EXPECT_EQ(std::min(arrow.first_end.x(), arrow.second_end.x()), 15.0);
    EXPECT_EQ(std::max(arrow.first_end.x(), arrow.second_end.x()), 25.0);
    EXPECT_EQ(arrow.first_end.y(), 17.5);
    EXPECT_EQ(arrow.second_end.y(), 17.5);
}

// Both lines end at the tip: a brush, which lifts to a point, draws the two sides alike.
TEST(ArrowTest, BothLinesOfAnArrowEndAtItsTip) {
    const std::vector<DrawCall> calls = draw_arrow(QStyle::PE_IndicatorArrowRight);

    ASSERT_EQ(calls.size(), 2u);
    const QPointF tip(22.5, 20);
    for (const DrawCall &call : calls) {
        ASSERT_EQ(call.path.elementCount(), 2);
        EXPECT_EQ(call.transform.map(QPointF(call.path.elementAt(1))), tip);
        EXPECT_EQ(call.pen.capStyle(), Qt::RoundCap);
    }
}

// The lines of an arrow slope: without smoothing, they are stairs of pixels. The painter gets
// its render hints back.
TEST(ArrowTest, ArrowAsksForSmoothLinesAndRestoresThePainter) {
    hpq::HandPaintStyle style(hpq::sketch_theme());
    const QStyleOption option = arrow_option();
    QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    const QPen pen_before = painter.pen();

    style.drawPrimitive(QStyle::PE_IndicatorArrowDown, &option, &painter);

    EXPECT_FALSE(painter.testRenderHint(QPainter::Antialiasing));
    EXPECT_EQ(painter.pen(), pen_before);
    painter.end();
    // A pixel on the edge of a line is between the color of the paper and the color of the line.
    bool has_smoothed_pixel = false;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const int gray = qGray(image.pixel(x, y));
            has_smoothed_pixel = has_smoothed_pixel || (gray > 40 && gray < 215);
        }
    }
    EXPECT_TRUE(has_smoothed_pixel);
}
