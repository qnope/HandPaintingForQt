#include "ArrowCalls.h"
#include "StyleRendering.h"

#include <hpq/Themes.h>

#include <gtest/gtest.h>

#include <QAbstractSpinBox>
#include <QDoubleSpinBox>
#include <QColor>
#include <QPalette>
#include <QSpinBox>

#include <algorithm>
#include <vector>

using hpq::test::Arrow;
using hpq::test::DrawCall;

namespace {

bool is_dark_outline(const DrawCall &call, const QPalette &palette) {
    return call.kind == DrawCall::Kind::Path && call.pen.style() != Qt::NoPen &&
           call.pen.color() == palette.color(QPalette::Dark);
}

void expect_flat_frame_and_arrows(QAbstractSpinBox &spin_box) {
    spin_box.resize(120, 30);
    const QPalette palette = hpq::sketch_theme().palette;

    const std::vector<DrawCall> calls = hpq::test::render_with_style(spin_box);

    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(std::count_if(calls.begin(), calls.end(),
                            [&palette](const DrawCall &call) { return is_dark_outline(call, palette); }),
              1);
    // One arrow up and one arrow down, each two lines in the ButtonText color.
    const QColor button_text = palette.color(QPalette::ButtonText);
    EXPECT_EQ(hpq::test::count_arrows(calls, Arrow::Direction::Up, button_text), 1);
    EXPECT_EQ(hpq::test::count_arrows(calls, Arrow::Direction::Down, button_text), 1);
}

}  // namespace

TEST(SpinBoxTest, SpinBoxDrawsDarkFrameAndUpAndDownArrowsWithoutImage) {
    QSpinBox spin_box;
    expect_flat_frame_and_arrows(spin_box);
}

TEST(SpinBoxTest, DoubleSpinBoxDrawsDarkFrameAndUpAndDownArrowsWithoutImage) {
    QDoubleSpinBox spin_box;
    expect_flat_frame_and_arrows(spin_box);
}
