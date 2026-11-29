#pragma once

#include "RecordingPaintDevice.h"

#include <QColor>
#include <QPen>
#include <QPointF>

#include <vector>

namespace hpq::test {

// An arrow as a HandPaintStyle draws it: two lines of one pen that end at the same point, its
// tip, an open V.
struct Arrow {
    enum class Direction { Up, Down, Left, Right };

    // The side the tip points to.
    Direction direction = Direction::Up;
    // The tip, and where each of the two lines starts, in device coordinates.
    QPointF tip;
    QPointF first_end;
    QPointF second_end;
    QPen pen;
};

// The arrows among `calls`, in the order they were drawn. An arrow is two calls in a row that
// each draw one line with the same pen: the lines end at the same point, and start at the same
// distance from it on each side, across the direction of the arrow.
std::vector<Arrow> arrows(const std::vector<DrawCall> &calls);

// How many arrows of `calls` point to `direction` and are drawn in `color`.
int count_arrows(const std::vector<DrawCall> &calls, Arrow::Direction direction, const QColor &color);

}  // namespace hpq::test
