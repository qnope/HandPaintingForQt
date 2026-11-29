#include "MainWindow.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTableView>
#include <QTreeView>
#include <gtest/gtest.h>
#include <hpq/HandPaintEffect.h>
#include <hpq/HandPaintStyle.h>
#include <hpq/Themes.h>

namespace {
template <typename T> T *find(hpq::example::MainWindow &w, const char *name)
{
    return w.findChild<T *>(name);
}
} // namespace

TEST(MainWindow, WidgetsOfTheUiExist)
{
    hpq::example::MainWindow w;
    EXPECT_NE(find<QLabel>(w, "label"), nullptr);
    EXPECT_NE(find<QCheckBox>(w, "checkBox"), nullptr);
    EXPECT_NE(find<QLineEdit>(w, "lineEdit"), nullptr);
    EXPECT_NE(find<QGroupBox>(w, "groupBox"), nullptr);
    EXPECT_NE(find<QComboBox>(w, "comboBox"), nullptr);
    EXPECT_NE(find<QComboBox>(w, "antialiasingComboBox"), nullptr);
    EXPECT_NE(find<QTableView>(w, "tableView"), nullptr);
    EXPECT_NE(find<QTreeView>(w, "treeView"), nullptr);
    EXPECT_NE(find<QGraphicsView>(w, "graphicsView"), nullptr);
    EXPECT_NE(find<QStatusBar>(w, "statusbar"), nullptr);

    auto *file = find<QMenu>(w, "menuFile");
    auto *edit = find<QMenu>(w, "menuEdit");
    ASSERT_NE(file, nullptr);
    ASSERT_NE(edit, nullptr);
    EXPECT_EQ(file->title(), "File");
    EXPECT_EQ(edit->title(), "Edit");
    EXPECT_TRUE(file->actions().isEmpty());
    EXPECT_TRUE(edit->actions().isEmpty());
}

TEST(MainWindow, HelpMenuHoldsAbout)
{
    hpq::example::MainWindow w;
    auto *help = find<QMenu>(w, "menuHelp");
    ASSERT_NE(help, nullptr);
    EXPECT_EQ(help->title(), "Help");
    ASSERT_EQ(help->actions().size(), 1);
    EXPECT_EQ(help->actions().first(), find<QAction>(w, "actionAbout"));
    EXPECT_EQ(help->actions().first()->text(), "About Hand Painting for Qt");
}

TEST(MainWindow, ThemeControlsHaveToolTips)
{
    hpq::example::MainWindow w;
    EXPECT_FALSE(find<QComboBox>(w, "comboBox")->toolTip().isEmpty());
    EXPECT_FALSE(find<QCheckBox>(w, "checkBox")->toolTip().isEmpty());
}

// A label that is its own buddy is told of its own destruction, after its QLabel part is
// destroyed: a debug build of Qt stops on an assertion there.
TEST(MainWindow, LabelBuddyIsTheComboBox)
{
    hpq::example::MainWindow w;
    auto *label = find<QLabel>(w, "label");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->buddy(), find<QComboBox>(w, "comboBox"));
}

TEST(MainWindow, ComboBoxHoldsTheThemesThenNoTheme)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "comboBox");
    ASSERT_NE(combo, nullptr);
    ASSERT_EQ(combo->count(), 10);
    EXPECT_EQ(combo->itemText(0), "Sketch");
    EXPECT_EQ(combo->itemText(1), "China Ink");
    EXPECT_EQ(combo->itemText(2), "Black slate and chalk");
    EXPECT_EQ(combo->itemText(3), "School notebook");
    EXPECT_EQ(combo->itemText(4), "Velleda");
    EXPECT_EQ(combo->itemText(5), "Watercolor");
    EXPECT_EQ(combo->itemText(6), "Blueprint");
    EXPECT_EQ(combo->itemText(7), "Invisible ink");
    EXPECT_EQ(combo->itemText(8), "Highlighter");
    EXPECT_EQ(combo->itemText(9), "No theme");
}

TEST(MainWindow, TableViewUsesTheTableModel)
{
    hpq::example::MainWindow w;
    auto *model = qobject_cast<QStandardItemModel *>(find<QTableView>(w, "tableView")->model());
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->rowCount(), 300);
    EXPECT_EQ(model->columnCount(), 10);
}

TEST(MainWindow, TreeViewUsesTheTreeModel)
{
    hpq::example::MainWindow w;
    auto *model = qobject_cast<QStandardItemModel *>(find<QTreeView>(w, "treeView")->model());
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->rowCount(), 20);
}

namespace {
template <typename T> bool scene_has(QGraphicsScene *scene)
{
    for (auto *item : scene->items()) {
        if (qgraphicsitem_cast<T *>(item))
            return true;
    }
    return false;
}
} // namespace

TEST(MainWindow, SceneContainsEachShapeKind)
{
    hpq::example::MainWindow w;
    auto *scene = find<QGraphicsView>(w, "graphicsView")->scene();
    ASSERT_NE(scene, nullptr);
    EXPECT_TRUE(scene_has<QGraphicsRectItem>(scene));
    EXPECT_TRUE(scene_has<QGraphicsEllipseItem>(scene));
    EXPECT_TRUE(scene_has<QGraphicsLineItem>(scene));
    EXPECT_TRUE(scene_has<QGraphicsPolygonItem>(scene));
    EXPECT_TRUE(scene_has<QGraphicsSimpleTextItem>(scene) || scene_has<QGraphicsTextItem>(scene));
}

namespace {
bool has_hand_paint_effect(const QWidget &widget)
{
    return qobject_cast<hpq::HandPaintEffect *>(widget.graphicsEffect()) != nullptr;
}

constexpr int SketchIndex = 0;
constexpr int ChinaInkIndex = 1;
constexpr int BlackSlateIndex = 2;
constexpr int SchoolNotebookIndex = 3;
constexpr int VelledaIndex = 4;
constexpr int WatercolorIndex = 5;
constexpr int BlueprintIndex = 6;
constexpr int InvisibleInkIndex = 7;
constexpr int HighlighterIndex = 8;
constexpr int NoThemeIndex = 9;
// The index of a combo box without a current entry.
constexpr int NoEntryIndex = -1;

// True when `window` has nothing of a theme: no effect, no palette or font of its own, and a
// style that is not a HandPaintStyle.
bool is_drawn_by_qt(const QWidget &window)
{
    return window.graphicsEffect() == nullptr && !window.testAttribute(Qt::WA_SetPalette) &&
           !window.testAttribute(Qt::WA_SetFont) &&
           qobject_cast<hpq::HandPaintStyle *>(window.style()) == nullptr;
}

// Shows `menu` as a click on its title in the menu bar does.
void open_menu(QMenu &menu)
{
    menu.popup(QPoint(10, 10));
    QApplication::processEvents();
}
} // namespace

TEST(MainWindow, StartsWithTheSketchThemeApplied)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "comboBox");
    ASSERT_NE(combo, nullptr);
    EXPECT_EQ(combo->currentIndex(), SketchIndex);
    EXPECT_EQ(combo->currentText(), "Sketch");
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::sketch_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, AboutOpensAMessageBoxInTheThemeOfTheWindow)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(BlackSlateIndex);
    find<QAction>(w, "actionAbout")->trigger();
    auto *about = w.findChild<QMessageBox *>();
    ASSERT_NE(about, nullptr);
    EXPECT_TRUE(about->isVisible());
    EXPECT_TRUE(has_hand_paint_effect(*about));
    EXPECT_EQ(about->palette(), hpq::slate_theme().palette);
    about->close();
}

TEST(MainWindow, WithoutThemeAboutOpensAPlainMessageBox)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoEntryIndex);
    find<QAction>(w, "actionAbout")->trigger();
    auto *about = w.findChild<QMessageBox *>();
    ASSERT_NE(about, nullptr);
    EXPECT_EQ(about->graphicsEffect(), nullptr);
    about->close();
}

TEST(MainWindow, WithNoThemeAboutOpensAPlainMessageBox)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoThemeIndex);
    find<QAction>(w, "actionAbout")->trigger();
    auto *about = w.findChild<QMessageBox *>();
    ASSERT_NE(about, nullptr);
    EXPECT_TRUE(about->isVisible());
    EXPECT_TRUE(is_drawn_by_qt(*about));
    about->close();
}

TEST(MainWindow, HachuresCheckBoxStartsUnchecked)
{
    hpq::example::MainWindow w;
    auto *check_box = find<QCheckBox>(w, "checkBox");
    ASSERT_NE(check_box, nullptr);
    EXPECT_EQ(check_box->text(), "Hachures");
    EXPECT_FALSE(check_box->isChecked());
}

TEST(MainWindow, CheckingHachuresAppliesTheHatchedSketchTheme)
{
    hpq::example::MainWindow w;
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::sketch_theme(hpq::FillStyle::Hachure).palette);
    EXPECT_NE(w.palette(), hpq::sketch_theme().palette);
}

TEST(MainWindow, UncheckingHachuresAppliesTheSolidSketchThemeAgain)
{
    hpq::example::MainWindow w;
    auto *check_box = find<QCheckBox>(w, "checkBox");
    check_box->setChecked(true);
    check_box->setChecked(false);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::sketch_theme().palette);
}

TEST(MainWindow, AntialiasingComboBoxListsTheModesAndStartsAtAlways)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "antialiasingComboBox");
    ASSERT_NE(combo, nullptr);
    ASSERT_EQ(combo->count(), 3);
    EXPECT_EQ(combo->itemText(0), "Never");
    EXPECT_EQ(combo->itemText(1), "Always");
    EXPECT_EQ(combo->itemText(2), "Only when asked by Qt");
    EXPECT_EQ(combo->currentText(), "Always");
    auto *label = find<QLabel>(w, "antialiasingLabel");
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->buddy(), combo);
}

TEST(MainWindow, ChoosingAnAntialiasingModeAppliesTheThemeAgain)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(ChinaInkIndex);
    find<QComboBox>(w, "antialiasingComboBox")->setCurrentIndex(0);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::china_ink_theme().palette);
}

TEST(MainWindow, ChoosingAnAntialiasingModeWithoutCurrentEntryKeepsTheThemeRemoved)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoEntryIndex);
    find<QComboBox>(w, "antialiasingComboBox")->setCurrentIndex(2);
    EXPECT_EQ(w.graphicsEffect(), nullptr);
}

TEST(MainWindow, CheckingHachuresWithoutCurrentEntryKeepsTheThemeRemoved)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoEntryIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_EQ(w.graphicsEffect(), nullptr);
}

TEST(MainWindow, CheckingHachuresUnderChinaInkAppliesTheHatchedChinaInkTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(ChinaInkIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::china_ink_theme(hpq::FillStyle::Hachure).palette);
    EXPECT_NE(w.palette(), hpq::china_ink_theme().palette);
}

TEST(MainWindow, CheckingHachuresUnderBlackSlateAppliesTheHatchedSlateTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(BlackSlateIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::slate_theme(hpq::FillStyle::Hachure).palette);
}

TEST(MainWindow, SelectingNoEntryRemovesTheSketchTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoEntryIndex);
    EXPECT_EQ(w.graphicsEffect(), nullptr);
    EXPECT_NE(w.palette(), hpq::sketch_theme().palette);
}

TEST(MainWindow, SelectingNoThemeLeavesTheWindowAsQtDrawsIt)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoThemeIndex);
    EXPECT_TRUE(is_drawn_by_qt(w));
    EXPECT_EQ(w.palette(), QApplication::palette(&w));
    EXPECT_EQ(w.font(), QApplication::font(&w));
    for (const QWidget *descendant : w.findChildren<QWidget *>()) {
        EXPECT_EQ(qobject_cast<hpq::HandPaintStyle *>(descendant->style()), nullptr)
            << descendant->metaObject()->className();
    }
}

// The hachures and the smoothing are those of a theme.
TEST(MainWindow, NoThemeDisablesTheSettingsOfATheme)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "comboBox");
    auto *check_box = find<QCheckBox>(w, "checkBox");
    auto *antialiasing_label = find<QLabel>(w, "antialiasingLabel");
    auto *antialiasing_combo = find<QComboBox>(w, "antialiasingComboBox");
    EXPECT_TRUE(check_box->isEnabled());
    EXPECT_TRUE(antialiasing_label->isEnabled());
    EXPECT_TRUE(antialiasing_combo->isEnabled());

    combo->setCurrentIndex(NoThemeIndex);
    EXPECT_FALSE(check_box->isEnabled());
    EXPECT_FALSE(antialiasing_label->isEnabled());
    EXPECT_FALSE(antialiasing_combo->isEnabled());
    EXPECT_TRUE(combo->isEnabled());

    combo->setCurrentIndex(VelledaIndex);
    EXPECT_TRUE(check_box->isEnabled());
    EXPECT_TRUE(antialiasing_label->isEnabled());
    EXPECT_TRUE(antialiasing_combo->isEnabled());
}

// A menu is a window of its own, themed when it opens: it gives its theme back too.
TEST(MainWindow, MenuOpenedUnderAThemeIsDrawnByQtWithNoTheme)
{
    hpq::example::MainWindow w;
    auto *help = find<QMenu>(w, "menuHelp");
    ASSERT_NE(help, nullptr);
    open_menu(*help);
    ASSERT_TRUE(has_hand_paint_effect(*help));
    help->hide();

    find<QComboBox>(w, "comboBox")->setCurrentIndex(NoThemeIndex);
    open_menu(*help);

    EXPECT_TRUE(is_drawn_by_qt(*help));
    help->hide();
}

TEST(MainWindow, MenuTakesTheThemeChosenAfterNoTheme)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "comboBox");
    auto *help = find<QMenu>(w, "menuHelp");
    ASSERT_NE(help, nullptr);
    combo->setCurrentIndex(NoThemeIndex);
    open_menu(*help);
    ASSERT_TRUE(is_drawn_by_qt(*help));
    help->hide();

    combo->setCurrentIndex(BlackSlateIndex);
    open_menu(*help);

    EXPECT_TRUE(has_hand_paint_effect(*help));
    EXPECT_EQ(help->palette(), hpq::slate_theme().palette);
    help->hide();
}

// The list of the themes is open, under a theme, when "No theme" is chosen in it.
TEST(MainWindow, ListOfTheThemesIsDrawnByQtWithNoTheme)
{
    hpq::example::MainWindow w;
    w.show();
    auto *combo = find<QComboBox>(w, "comboBox");
    combo->showPopup();
    QApplication::processEvents();
    QWidget *list_window = combo->view()->window();
    ASSERT_NE(list_window, &w);
    ASSERT_TRUE(has_hand_paint_effect(*list_window));

    combo->setCurrentIndex(NoThemeIndex);
    combo->hidePopup();
    QApplication::processEvents();

    EXPECT_TRUE(is_drawn_by_qt(*list_window));
    EXPECT_FALSE(combo->view()->testAttribute(Qt::WA_SetPalette));
    EXPECT_NE(combo->view()->font().family(), hpq::sketch_theme().font.family());
}

TEST(MainWindow, SelectingChinaInkAppliesTheChinaInkTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(ChinaInkIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::china_ink_theme().palette);
    EXPECT_EQ(w.font().family(), "Kaushan Script");
}

TEST(MainWindow, SelectingBlackSlateAppliesTheSlateTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(BlackSlateIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::slate_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, SelectingSchoolNotebookAppliesTheNotebookTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(SchoolNotebookIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::notebook_theme().palette);
    EXPECT_EQ(w.font().family(), "Playwrite FR Moderne");
}

TEST(MainWindow, CheckingHachuresUnderSchoolNotebookAppliesTheHatchedNotebookTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(SchoolNotebookIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::notebook_theme(hpq::FillStyle::Hachure).palette);
    EXPECT_NE(w.palette(), hpq::notebook_theme().palette);
}

TEST(MainWindow, SelectingVelledaAppliesTheVelledaTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(VelledaIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::velleda_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, CheckingHachuresUnderVelledaAppliesTheHatchedVelledaTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(VelledaIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::velleda_theme(hpq::FillStyle::Hachure).palette);
}

TEST(MainWindow, SelectingWatercolorAppliesTheWatercolorTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(WatercolorIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::watercolor_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, CheckingHachuresUnderWatercolorAppliesTheHatchedWatercolorTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(WatercolorIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::watercolor_theme(hpq::FillStyle::Hachure).palette);
}

TEST(MainWindow, SelectingBlueprintAppliesTheBlueprintTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(BlueprintIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::blueprint_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
    EXPECT_EQ(w.font().capitalization(), QFont::AllUppercase);
}

TEST(MainWindow, CheckingHachuresUnderBlueprintAppliesTheHatchedBlueprintTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(BlueprintIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::blueprint_theme(hpq::FillStyle::Hachure).palette);
}

TEST(MainWindow, SelectingInvisibleInkAppliesTheInvisibleInkTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(InvisibleInkIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::invisible_ink_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, CheckingHachuresUnderInvisibleInkAppliesTheHatchedInvisibleInkTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(InvisibleInkIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::invisible_ink_theme(hpq::FillStyle::Hachure).palette);
}

TEST(MainWindow, SelectingHighlighterAppliesTheHighlighterTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(HighlighterIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::highlighter_theme().palette);
    EXPECT_EQ(w.font().family(), "Architects Daughter");
}

TEST(MainWindow, CheckingHachuresUnderHighlighterAppliesTheHatchedHighlighterTheme)
{
    hpq::example::MainWindow w;
    find<QComboBox>(w, "comboBox")->setCurrentIndex(HighlighterIndex);
    find<QCheckBox>(w, "checkBox")->setChecked(true);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::highlighter_theme(hpq::FillStyle::Hachure).palette);
}

class MainWindowOtherTheme : public ::testing::TestWithParam<int>
{
};

TEST_P(MainWindowOtherTheme, SelectingSketchAgainAppliesTheSketchTheme)
{
    hpq::example::MainWindow w;
    auto *combo = find<QComboBox>(w, "comboBox");
    combo->setCurrentIndex(GetParam());
    combo->setCurrentIndex(SketchIndex);
    EXPECT_TRUE(has_hand_paint_effect(w));
    EXPECT_EQ(w.palette(), hpq::sketch_theme().palette);
}

INSTANTIATE_TEST_SUITE_P(NoEntryNoThemeAndEveryOtherTheme, MainWindowOtherTheme,
                         ::testing::Values(NoEntryIndex, NoThemeIndex, ChinaInkIndex, BlackSlateIndex,
                                           SchoolNotebookIndex, VelledaIndex, WatercolorIndex, BlueprintIndex,
                                           InvisibleInkIndex, HighlighterIndex));
