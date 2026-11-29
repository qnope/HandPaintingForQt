#include "ArrowCalls.h"
#include "RecordingPaintDevice.h"
#include "StyleRendering.h"

#include <hpq/Themes.h>

#include <gtest/gtest.h>

#include <QComboBox>
#include <QPalette>

#include <algorithm>
#include <vector>

namespace {

using hpq::test::DrawCall;

std::vector<DrawCall> render_combo_box(bool is_editable) {
    QComboBox combo_box;
    combo_box.setEditable(is_editable);
    combo_box.addItem("A");
    combo_box.resize(120, 30);
    return hpq::test::render_with_style(combo_box);
}

std::size_t count_dark_outlines(const std::vector<DrawCall> &calls) {
    const QColor dark = hpq::sketch_theme().palette.color(QPalette::Dark);
    return std::count_if(calls.begin(), calls.end(), [&dark](const DrawCall &call) {
        return call.kind == DrawCall::Kind::Path && call.pen.style() != Qt::NoPen && call.pen.color() == dark;
    });
}

// The down arrows in the ButtonText color: two lines that meet at a tip pointing down.
int count_down_arrows(const std::vector<DrawCall> &calls) {
    return hpq::test::count_arrows(calls, hpq::test::Arrow::Direction::Down,
                                   hpq::sketch_theme().palette.color(QPalette::ButtonText));
}

void expect_flat_combo_box(const std::vector<DrawCall> &calls) {
    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(count_dark_outlines(calls), 1u);
    EXPECT_EQ(count_down_arrows(calls), 1);
}

}  // namespace

TEST(ComboBoxTest, NonEditableComboBoxIsDarkOutlineAndDownArrowWithoutImage) {
    expect_flat_combo_box(render_combo_box(false));
}

TEST(ComboBoxTest, EditableComboBoxIsDarkOutlineAndDownArrowWithoutImage) {
    expect_flat_combo_box(render_combo_box(true));
}
