#include "ArrowCalls.h"
#include "RecordingPaintDevice.h"
#include "StyleRendering.h"

#include <hpq/HandPaintStyle.h>
#include <hpq/Themes.h>

#include <gtest/gtest.h>

#include <QHeaderView>
#include <QPainter>
#include <QPalette>
#include <QRect>
#include <QStyleOption>
#include <QStyleOptionHeader>
#include <QTableWidget>
#include <QTreeWidget>

#include <vector>

// The arrows of the views, which Fusion draws from cached pixmaps: the one of a branch of a
// tree, and the one of the sorted section of a header.

namespace {

using hpq::test::Arrow;
using hpq::test::DrawCall;

const QRect ArrowRect(10, 10, 20, 20);

std::vector<DrawCall> draw_primitive(QStyle::PrimitiveElement element, const QStyleOption &option) {
    hpq::HandPaintStyle style(hpq::sketch_theme());
    hpq::test::RecordingPaintDevice device;
    {
        QPainter painter(&device);
        style.drawPrimitive(element, &option, &painter);
    }
    return device.engine().calls();
}

std::vector<DrawCall> draw_branch(QStyle::State state, Qt::LayoutDirection direction = Qt::LeftToRight) {
    QStyleOption option;
    option.rect = ArrowRect;
    option.palette = hpq::sketch_theme().palette;
    option.state = state;
    option.direction = direction;
    return draw_primitive(QStyle::PE_IndicatorBranch, option);
}

std::vector<DrawCall> draw_header_arrow(QStyleOptionHeader::SortIndicator sort_indicator) {
    QStyleOptionHeader option;
    option.rect = ArrowRect;
    option.palette = hpq::sketch_theme().palette;
    option.state = QStyle::State_Enabled;
    option.sortIndicator = sort_indicator;
    return draw_primitive(QStyle::PE_IndicatorHeaderArrow, option);
}

// One arrow and nothing else: two lines in the color of `role`, with a tip on the side of
// `direction`.
void expect_one_arrow(const std::vector<DrawCall> &calls, Arrow::Direction direction, QPalette::ColorRole role) {
    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(calls.size(), 2u);
    EXPECT_EQ(hpq::test::count_arrows(calls, direction, hpq::sketch_theme().palette.color(role)), 1);
}

}  // namespace

TEST(ViewArrowTest, ClosedBranchIsAnArrowToTheRight) {
    expect_one_arrow(draw_branch(QStyle::State_Enabled | QStyle::State_Children), Arrow::Direction::Right,
                     QPalette::Text);
}

TEST(ViewArrowTest, OpenBranchIsAnArrowDown) {
    expect_one_arrow(draw_branch(QStyle::State_Enabled | QStyle::State_Children | QStyle::State_Open),
                     Arrow::Direction::Down, QPalette::Text);
}

// From right to left, the text of a branch is on the left of its arrow.
TEST(ViewArrowTest, ClosedBranchFromRightToLeftIsAnArrowToTheLeft) {
    expect_one_arrow(draw_branch(QStyle::State_Enabled | QStyle::State_Children, Qt::RightToLeft),
                     Arrow::Direction::Left, QPalette::Text);
}

TEST(ViewArrowTest, BranchWithoutChildrenHasNoArrow) {
    EXPECT_TRUE(draw_branch(QStyle::State_Enabled).empty());
    EXPECT_TRUE(draw_branch(QStyle::State_Enabled | QStyle::State_Open).empty());
}

TEST(ViewArrowTest, HeaderSortedUpIsAnArrowUp) {
    expect_one_arrow(draw_header_arrow(QStyleOptionHeader::SortUp), Arrow::Direction::Up, QPalette::ButtonText);
}

TEST(ViewArrowTest, HeaderSortedDownIsAnArrowDown) {
    expect_one_arrow(draw_header_arrow(QStyleOptionHeader::SortDown), Arrow::Direction::Down, QPalette::ButtonText);
}

TEST(ViewArrowTest, HeaderThatIsNotSortedHasNoArrow) {
    EXPECT_TRUE(draw_header_arrow(QStyleOptionHeader::None).empty());
}

// A tree draws its branches with the style: an open one and a closed one, and no image.
TEST(ViewArrowTest, TreeDrawsTheArrowsOfItsBranchesWithoutImage) {
    QTreeWidget tree;
    tree.setHeaderHidden(true);
    auto *open_branch = new QTreeWidgetItem(&tree, {"Open"});
    new QTreeWidgetItem(open_branch, {"Leaf"});
    auto *closed_branch = new QTreeWidgetItem(&tree, {"Closed"});
    new QTreeWidgetItem(closed_branch, {"Leaf"});
    open_branch->setExpanded(true);
    tree.resize(160, 120);

    const std::vector<DrawCall> calls = hpq::test::render_with_style(tree);

    const QColor text = hpq::sketch_theme().palette.color(QPalette::Text);
    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(hpq::test::count_arrows(calls, Arrow::Direction::Down, text), 1);
    EXPECT_EQ(hpq::test::count_arrows(calls, Arrow::Direction::Right, text), 1);
}

// A header shows how its table is sorted with the arrow of the style, and no image.
TEST(ViewArrowTest, SortedTableDrawsTheArrowOfItsHeaderWithoutImage) {
    QTableWidget table(2, 2);
    table.setHorizontalHeaderLabels({"First", "Second"});
    table.verticalHeader()->hide();
    table.setSortingEnabled(true);
    table.horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    table.resize(260, 120);

    const std::vector<DrawCall> calls = hpq::test::render_with_style(table);

    const QColor button_text = hpq::sketch_theme().palette.color(QPalette::ButtonText);
    EXPECT_FALSE(hpq::test::has_image(calls));
    EXPECT_EQ(hpq::test::arrows(calls).size(), 1u);
    EXPECT_EQ(hpq::test::count_arrows(calls, Arrow::Direction::Down, button_text), 1);
}
