#include <hpq/RoughGeometry.h>

#include <QLineF>
#include <QPainterPath>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace {

// The seed of the hand: the tests draw the same paths at every run.
constexpr std::uint32_t HandSeed = 2024;

QPainterPath line_path(QPointF from, QPointF to)
{
    QPainterPath path(from);
    path.lineTo(to);
    return path;
}

// Distance from a point to the segment [a, b].
double distance_to_segment(QPointF point, QPointF a, QPointF b)
{
    const QPointF ab = b - a;
    const double length_squared = QPointF::dotProduct(ab, ab);
    const double t = length_squared == 0.0
                         ? 0.0
                         : std::clamp(QPointF::dotProduct(point - a, ab) / length_squared, 0.0, 1.0);
    return QLineF(point, a + t * ab).length();
}

double distance(QPointF a, QPointF b) { return QLineF(a, b).length(); }

QPointF element_point(const QPainterPath &path, int index)
{
    const QPainterPath::Element element = path.elementAt(index);
    return {element.x, element.y};
}

QPointF first_point(const QPainterPath &path) { return element_point(path, 0); }

QPointF last_point(const QPainterPath &path) { return element_point(path, path.elementCount() - 1); }

hpq::RoughOptions rough_options(double roughness)
{
    hpq::RoughOptions options;
    options.roughness = roughness;
    options.stroke_count = 2;
    options.max_offset = 5.0;
    options.seed = HandSeed;
    return options;
}

std::vector<QPainterPath> rough_line_outline(double roughness, std::uint32_t seed)
{
    return hpq::rough_outline(line_path({0, 0}, {100, 0}), rough_options(roughness), seed);
}

const QPointF LineStart(0, 0);
const QPointF LineEnd(100, 0);

// The first stroke that the hand of `hand_seed` draws for the line, with a seed of the shape
// that is the same for every hand.
QPainterPath first_line_stroke(std::uint32_t hand_seed)
{
    constexpr std::uint32_t seed = 42;
    hpq::RoughOptions options = rough_options(1.0);
    options.seed = hand_seed;
    return hpq::rough_outline(line_path(LineStart, LineEnd), options, seed).at(0);
}

bool differ(const QPainterPath &first, const QPainterPath &second)
{
    if (first.elementCount() != second.elementCount())
        return true;
    for (int i = 0; i < first.elementCount(); ++i) {
        if (distance(element_point(first, i), element_point(second, i)) > 1e-9)
            return true;
    }
    return false;
}

// An offset of exactly max_offset can measure a few ulps more, depending on the platform.
const double RoundingTolerance = 1e-9;

}  // namespace

TEST(RoughGeometry, LineOutlineHasStrokeCountStrokesNearTheSegment)
{
    const double max_offset = 5.0;
    const std::vector<QPainterPath> strokes = rough_line_outline(1.0, 42);

    ASSERT_EQ(2u, strokes.size());
    for (const QPainterPath &stroke : strokes) {
        ASSERT_GE(stroke.elementCount(), 2);
        EXPECT_LE(distance(first_point(stroke), LineStart), max_offset + RoundingTolerance);
        EXPECT_LE(distance(last_point(stroke), LineEnd), max_offset + RoundingTolerance);
        for (int i = 0; i < stroke.elementCount(); ++i)
            EXPECT_LE(distance_to_segment(element_point(stroke, i), LineStart, LineEnd), max_offset + RoundingTolerance);
    }
}

// A hand is steady along a short line: the two lines of an arrow meet at its tip.
TEST(RoughGeometry, ShortLineWobblesByAtMostATenthOfItsLength)
{
    const QPointF start(3, 4);
    const QPointF end(11, 10);
    const double tenth_of_length = 1.0;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        const std::vector<QPainterPath> strokes = hpq::rough_outline(line_path(start, end), rough_options(1.0), seed);

        ASSERT_EQ(2u, strokes.size());
        for (const QPainterPath &stroke : strokes) {
            ASSERT_GE(stroke.elementCount(), 2);
            EXPECT_LE(distance(first_point(stroke), start), tenth_of_length + RoundingTolerance);
            EXPECT_LE(distance(last_point(stroke), end), tenth_of_length + RoundingTolerance);
            for (int i = 0; i < stroke.elementCount(); ++i)
                EXPECT_LE(distance_to_segment(element_point(stroke, i), start, end), tenth_of_length + RoundingTolerance);
        }
    }
}

// The farthest that a stroke of the outline of `line`, drawn with 20 seeds, goes from it.
double farthest_wobble(const QPainterPath &line, QPointF start, QPointF end)
{
    double farthest = 0.0;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        for (const QPainterPath &stroke : hpq::rough_outline(line, rough_options(1.0), seed)) {
            for (int i = 0; i < stroke.elementCount(); ++i)
                farthest = std::max(farthest, distance_to_segment(element_point(stroke, i), start, end));
        }
    }
    return farthest;
}

// A line ten times longer than max_offset is long enough to wobble as far as any line.
TEST(RoughGeometry, LineTenTimesLongerThanMaxOffsetKeepsItsWobble)
{
    const double max_offset = 5.0;
    const QPointF start(0, 0);
    const QPointF end(50, 0);

    EXPECT_GT(farthest_wobble(line_path(start, end), start, end), 0.8 * max_offset);
}

// Only a straight line is steadier: a short line that turns, as a check mark, keeps its wobble.
TEST(RoughGeometry, ShortLineThatTurnsKeepsItsWobble)
{
    const double max_offset = 5.0;
    const QPointF start(0, 0);
    const QPointF end(8, 0);
    QPainterPath there_and_back = line_path(start, end);
    there_and_back.lineTo(QPointF(4, 0));

    EXPECT_GT(farthest_wobble(there_and_back, start, end), 0.5 * max_offset);
}

TEST(RoughGeometry, DifferentSeedsGiveDifferentLineOutlines)
{
    const QPainterPath first = rough_line_outline(1.0, 1).at(0);
    const QPainterPath second = rough_line_outline(1.0, 2).at(0);

    EXPECT_TRUE(differ(first, second));
}

// A repaint asks for the same shape again: the drawing must not change.
TEST(RoughGeometry, TheSameHandGivesTheSameLineOutlineEveryTime)
{
    const QPainterPath first = first_line_stroke(HandSeed);
    const QPainterPath second = first_line_stroke(HandSeed);

    EXPECT_FALSE(differ(first, second));
}

TEST(RoughGeometry, AnotherHandGivesAnotherLineOutline)
{
    const QPainterPath first = first_line_stroke(HandSeed);
    const QPainterPath second = first_line_stroke(HandSeed + 1);

    EXPECT_TRUE(differ(first, second));
}

// Unless an application chooses another one, the hand is the same at every run.
TEST(RoughGeometry, TheSeedOfTheHandIsZeroByDefault)
{
    EXPECT_EQ(hpq::RoughOptions().seed, 0u);
}

TEST(RoughGeometry, ZeroRoughnessKeepsTheLineGeometry)
{
    const double tolerance = 0.01;
    const std::vector<QPainterPath> strokes = rough_line_outline(0.0, 42);

    ASSERT_EQ(2u, strokes.size());
    for (const QPainterPath &stroke : strokes) {
        ASSERT_GE(stroke.elementCount(), 2);
        EXPECT_LE(distance(first_point(stroke), LineStart), tolerance);
        EXPECT_LE(distance(last_point(stroke), LineEnd), tolerance);
        for (int i = 0; i < stroke.elementCount(); ++i)
            EXPECT_LE(distance_to_segment(element_point(stroke, i), LineStart, LineEnd), tolerance);
    }
}

// A hand that does not wobble draws the shape itself: its curves are not cut into lines.
TEST(RoughGeometry, WithoutWobbleThePathsAreTheShapeItself)
{
    QPainterPath shape;
    shape.addEllipse(QRectF(10, 20, 80, 40));
    hpq::RoughOptions without_roughness = rough_options(0.0);
    without_roughness.stroke_count = 3;
    hpq::RoughOptions without_offset = rough_options(1.0);
    without_offset.max_offset = 0.0;

    for (const hpq::RoughOptions &options : {without_roughness, without_offset}) {
        const std::vector<QPainterPath> strokes(static_cast<std::size_t>(options.stroke_count), shape);
        EXPECT_EQ(hpq::rough_outline(shape, options, 42), strokes);
        EXPECT_EQ(hpq::rough_frame_outline(shape, options, 42), strokes);
        EXPECT_EQ(hpq::rough_fill_area(shape, options, 42), shape);
    }
}

namespace {

struct NamedShape {
    const char *name;
    QPainterPath path;
};

void PrintTo(const NamedShape &shape, std::ostream *out) { *out << shape.name; }

QPainterPath rectangle_path()
{
    QPainterPath path;
    path.addRect(10, 10, 100, 50);
    return path;
}

QPainterPath ellipse_path()
{
    QPainterPath path;
    path.addEllipse(0, 0, 80, 40);
    return path;
}

QPainterPath triangle_path()
{
    QPainterPath path;
    path.addPolygon(QPolygonF({QPointF(0, 0), QPointF(100, 0), QPointF(50, 80), QPointF(0, 0)}));
    path.closeSubpath();
    return path;
}

QPainterPath rounded_rect_path()
{
    QPainterPath path;
    path.addRoundedRect(0, 0, 100, 60, 12, 12);
    return path;
}

QPainterPath closed_cubic_path()
{
    QPainterPath path(QPointF(0, 0));
    path.cubicTo(QPointF(40, -40), QPointF(80, 40), QPointF(100, 0));
    path.cubicTo(QPointF(80, 60), QPointF(20, 60), QPointF(0, 0));
    path.closeSubpath();
    return path;
}

class ClosedShapeOutline : public ::testing::TestWithParam<NamedShape> {};

std::string shape_name(const ::testing::TestParamInfo<NamedShape> &info) { return info.param.name; }

}  // namespace

TEST_P(ClosedShapeOutline, StrokesLookClosedAndStayNearTheShape)
{
    const double max_offset = 5.0;
    const QPainterPath &shape = GetParam().path;
    const QRectF allowed_area = shape.boundingRect().adjusted(-max_offset, -max_offset, max_offset, max_offset);

    for (std::uint32_t seed : {1u, 42u, 1234u}) {
        const std::vector<QPainterPath> strokes = hpq::rough_outline(shape, rough_options(1.0), seed);

        ASSERT_EQ(2u, strokes.size());
        for (const QPainterPath &stroke : strokes) {
            ASSERT_GE(stroke.elementCount(), 2);
            EXPECT_LE(distance(first_point(stroke), last_point(stroke)), max_offset);
            const QRectF bounds = stroke.boundingRect();
            EXPECT_TRUE(allowed_area.contains(bounds))
                << "seed " << seed << ": stroke bounds (" << bounds.left() << ", " << bounds.top() << ", "
                << bounds.right() << ", " << bounds.bottom() << ")";
        }
    }
}

INSTANTIATE_TEST_SUITE_P(RoughGeometry, ClosedShapeOutline,
                         ::testing::Values(NamedShape{"Rectangle", rectangle_path()},
                                           NamedShape{"Ellipse", ellipse_path()},
                                           NamedShape{"Triangle", triangle_path()},
                                           NamedShape{"RoundedRect", rounded_rect_path()},
                                           NamedShape{"ClosedCubic", closed_cubic_path()}),
                         shape_name);

namespace {

const QPointF OpenCubicStart(0, 0);
const QPointF OpenCubicEnd(100, 0);

QPainterPath open_cubic_path()
{
    QPainterPath path(OpenCubicStart);
    path.cubicTo(QPointF(30, -40), QPointF(70, 40), OpenCubicEnd);
    return path;
}

}  // namespace

TEST(RoughGeometry, OpenCubicOutlineStaysOpen)
{
    const double max_offset = 5.0;
    const QPointF start = OpenCubicStart;
    const QPointF end = OpenCubicEnd;
    const QPainterPath curve = open_cubic_path();

    for (std::uint32_t seed : {1u, 42u, 1234u}) {
        const std::vector<QPainterPath> strokes = hpq::rough_outline(curve, rough_options(1.0), seed);

        ASSERT_EQ(2u, strokes.size());
        for (const QPainterPath &stroke : strokes) {
            ASSERT_GE(stroke.elementCount(), 2);
            EXPECT_LE(distance(first_point(stroke), start), max_offset + RoundingTolerance);
            EXPECT_LE(distance(last_point(stroke), end), max_offset + RoundingTolerance);
            EXPECT_GT(distance(first_point(stroke), last_point(stroke)), max_offset);
        }
    }
}

namespace {

constexpr double DegreesPerRadian = 180.0 / 3.14159265358979323846;

// Largest change of direction, in degrees, between two consecutive segments of a polyline.
double max_turning_angle(const QPolygonF &polyline)
{
    double max_angle = 0.0;
    QPointF previous_direction;
    for (int i = 1; i < polyline.size(); ++i) {
        const QPointF direction = polyline[i] - polyline[i - 1];
        if (std::hypot(direction.x(), direction.y()) < 1e-6)
            continue;
        if (!previous_direction.isNull()) {
            const double cross = previous_direction.x() * direction.y() - previous_direction.y() * direction.x();
            const double angle = std::abs(std::atan2(cross, QPointF::dotProduct(previous_direction, direction)));
            max_angle = std::max(max_angle, angle * DegreesPerRadian);
        }
        previous_direction = direction;
    }
    return max_angle;
}

double max_turning_angle(const QPainterPath &path)
{
    double max_angle = 0.0;
    for (const QPolygonF &polyline : path.toSubpathPolygons())
        max_angle = std::max(max_angle, max_turning_angle(polyline));
    return max_angle;
}

class SmoothOutline : public ::testing::TestWithParam<NamedShape> {};

}  // namespace

// A hand-drawn stroke wobbles smoothly around the shape: it never kinks much more
// than the shape itself does, so it has no zigzag, hook or self-loop.
// The wobble tilts a stroke by up to 15 degrees, so a corner can open or close by twice
// as much. The allowed extra turn covers that for every seed: the standard distributions
// do not draw the same numbers with every standard library.
TEST_P(SmoothOutline, StrokesTurnAlmostAsGentlyAsTheShape)
{
    const double allowed_extra_turn = 35.0;
    const QPainterPath &shape = GetParam().path;
    const double shape_turn = max_turning_angle(shape);

    for (std::uint32_t seed : {1u, 42u, 1234u, 12345u}) {
        const std::vector<QPainterPath> strokes = hpq::rough_outline(shape, rough_options(1.0), seed);

        for (const QPainterPath &stroke : strokes)
            EXPECT_LE(max_turning_angle(stroke), shape_turn + allowed_extra_turn) << "seed " << seed;
    }
}

INSTANTIATE_TEST_SUITE_P(RoughGeometry, SmoothOutline,
                         ::testing::Values(NamedShape{"Line", line_path(LineStart, LineEnd)},
                                           NamedShape{"Rectangle", rectangle_path()},
                                           NamedShape{"Ellipse", ellipse_path()},
                                           NamedShape{"Triangle", triangle_path()},
                                           NamedShape{"RoundedRect", rounded_rect_path()},
                                           NamedShape{"ClosedCubic", closed_cubic_path()},
                                           NamedShape{"OpenCubic", open_cubic_path()}),
                         shape_name);
