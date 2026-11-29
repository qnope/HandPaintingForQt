#include "ArrowCalls.h"

#include <QLineF>

#include <algorithm>
#include <cmath>
#include <optional>

namespace hpq::test {

namespace {

bool is_same(qreal first, qreal second) { return std::abs(first - second) < 1e-6; }

bool is_same(const QPointF &first, const QPointF &second) {
    return is_same(first.x(), second.x()) && is_same(first.y(), second.y());
}

// The line that `call` draws with a pen, in device coordinates; nothing when it draws
// something else.
std::optional<QLineF> drawn_line(const DrawCall &call) {
    if (call.kind != DrawCall::Kind::Path || call.pen.style() == Qt::NoPen || call.path.elementCount() != 2 ||
        !call.path.elementAt(1).isLineTo()) {
        return std::nullopt;
    }
    return call.transform.map(QLineF(call.path.elementAt(0), call.path.elementAt(1)));
}

// The side the tip of a V points to, when its two ends are at the same distance on each side
// of the tip; nothing for another shape.
std::optional<Arrow::Direction> direction(const QPointF &tip, const QPointF &first_end, const QPointF &second_end) {
    const QPointF middle = (first_end + second_end) / 2;
    if (is_same(first_end, second_end)) {
        return std::nullopt;
    }
    if (is_same(first_end.y(), second_end.y()) && is_same(middle.x(), tip.x()) && !is_same(middle.y(), tip.y())) {
        return tip.y() < middle.y() ? Arrow::Direction::Up : Arrow::Direction::Down;
    }
    if (is_same(first_end.x(), second_end.x()) && is_same(middle.y(), tip.y()) && !is_same(middle.x(), tip.x())) {
        return tip.x() < middle.x() ? Arrow::Direction::Left : Arrow::Direction::Right;
    }
    return std::nullopt;
}

// The arrow that the two calls draw together, or nothing.
std::optional<Arrow> arrow(const DrawCall &first, const DrawCall &second) {
    const std::optional<QLineF> first_line = drawn_line(first);
    const std::optional<QLineF> second_line = drawn_line(second);
    if (!first_line || !second_line || first.pen != second.pen || !is_same(first_line->p2(), second_line->p2())) {
        return std::nullopt;
    }
    const std::optional<Arrow::Direction> side = direction(first_line->p2(), first_line->p1(), second_line->p1());
    if (!side) {
        return std::nullopt;
    }
    return Arrow{*side, first_line->p2(), first_line->p1(), second_line->p1(), first.pen};
}

}  // namespace

std::vector<Arrow> arrows(const std::vector<DrawCall> &calls) {
    std::vector<Arrow> found;
    for (std::size_t index = 0; index + 1 < calls.size(); ++index) {
        if (const std::optional<Arrow> drawn = arrow(calls[index], calls[index + 1])) {
            found.push_back(*drawn);
            // The second line belongs to this arrow, not to the next one.
            ++index;
        }
    }
    return found;
}

int count_arrows(const std::vector<DrawCall> &calls, Arrow::Direction direction, const QColor &color) {
    const std::vector<Arrow> found = arrows(calls);
    return static_cast<int>(std::count_if(found.begin(), found.end(), [&](const Arrow &each) {
        return each.direction == direction && each.pen.color() == color;
    }));
}

}  // namespace hpq::test
