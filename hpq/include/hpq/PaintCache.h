#pragma once

#include <hpq/Export.h>

#include <QImage>
#include <QPainterPath>
#include <QPointF>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hpq {

// Keeps what a hand paint engine made to draw its last shapes: their rough paths, and the
// images of their washes. A shape that is drawn again gets them back instead of having them
// made again, which is most of the work of a repaint.
// What is kept depends only on the shape and on how it is drawn, not on where: a cache serves
// one theme, and the shapes of a view that scrolls find their paths.
// It forgets nothing while a drawing goes on, and nothing that every drawing uses: a drawing
// finds what the one before it used, however much that takes. It forgets what is no longer
// drawn, at the end of a drawing (see end_drawing), so that it stays small.
class HPQ_EXPORT PaintCache {
public:
    // What the kept paths draw of a shape.
    enum class PathKind { Outline, FrameOutline, FillArea, Hachure };

    PaintCache();

    // The paths of `kind` for `shape`, drawn by the tool numbered `tool` with a line of
    // `width` pixels: the kept ones, or else the ones that `make` returns, which are then kept.
    template <typename Make>
    std::vector<QPainterPath> paths(PathKind kind, const QPainterPath &shape, int tool, double width, Make make) {
        const Key key{static_cast<std::uint32_t>(kind), static_cast<std::uint64_t>(tool), width, shape};
        if (const std::vector<QPainterPath> *kept = m_paths.find(key)) {
            return *kept;
        }
        std::vector<QPainterPath> made = make();
        ++m_made_count;
        m_paths.keep(key, made, byte_count_of(made));
        return made;
    }

    // The pieces of `area` cut as the tiling numbered `tiling` cuts it, for a device that maps
    // it with the scale `scale` and starts its pixels at `phase`, a fraction of a pixel: the
    // kept ones, or else the ones that `make` returns, which are then kept.
    template <typename Make>
    std::vector<QPainterPath> pieces(const QPainterPath &area, int tiling, double scale, const QPointF &phase,
                                     Make make) {
        const Key key{static_cast<std::uint32_t>(tiling), phase_bits(phase), scale, area};
        if (const std::vector<QPainterPath> *kept = m_pieces.find(key)) {
            return *kept;
        }
        std::vector<QPainterPath> made = make();
        ++m_made_count;
        m_pieces.keep(key, made, byte_count_of(made));
        return made;
    }

    // The image of the wash numbered `kind` that `pigment` leaves on `area`, for a device of
    // `device_pixel_ratio`: the kept one, or else the one that `make` returns, which is then kept.
    template <typename Make>
    QImage wash(const QPainterPath &area, std::uint64_t pigment, int kind, double device_pixel_ratio, Make make) {
        const Key key{static_cast<std::uint32_t>(kind), pigment, device_pixel_ratio, area};
        if (const QImage *kept = m_washes.find(key)) {
            return *kept;
        }
        QImage made = make();
        ++m_made_count;
        m_washes.keep(key, made, static_cast<std::size_t>(made.sizeInBytes()));
        return made;
    }

    // An image larger than this many bytes is not worth keeping: it would push out the others.
    static std::size_t largest_kept_wash();

    // About how many bytes the kept paths and images take.
    std::size_t byte_count() const;

    // How many times, since it was created, the cache did not have what it was asked for and
    // had it made: lists of paths, lists of pieces and washes. It stays the same while the
    // shapes that are drawn are shapes that it keeps.
    std::size_t made_count() const { return m_made_count; }

    // Tells that a drawing is over: the engine of a HandPaintDevice does it when its painter
    // ends. Once enough new paths, pieces or washes were kept since the last time, those that
    // no drawing has used since then are forgotten.
    void end_drawing();

    // Forgets everything.
    void clear();

private:
    // What a kept value was made from. Two keys are the same when they are the same bit for
    // bit: a shape that moved by a hair is another shape.
    struct Key {
        std::uint32_t kind;
        std::uint64_t variant;
        double parameter;
        QPainterPath shape;
    };
    struct HPQ_EXPORT KeyHash {
        std::size_t operator()(const Key &key) const;
    };
    struct HPQ_EXPORT KeyEqual {
        bool operator()(const Key &first, const Key &second) const;
    };
    // The bits of `phase`, close enough to tell two phases apart.
    static std::uint64_t phase_bits(const QPointF &phase);
    static std::size_t byte_count_of(const Key &key);
    static std::size_t byte_count_of(const std::vector<QPainterPath> &paths);

    // Two generations of kept values. A value found in the older one moves to the recent one.
    // The recent generation ends at the end of a drawing, once enough new values were kept in
    // it: it becomes the older one, and what was only in the older one is forgotten.
    // What the drawings use again and again is never new, so it never ends a generation and is
    // never forgotten, however much it takes. What is no longer drawn goes after two
    // generations: the cache holds at most two generations of it.
    template <typename Value>
    class Generations {
    public:
        const Value *find(const Key &key) {
            const auto recent = m_recent.find(key);
            if (recent != m_recent.end()) {
                return &recent->second.value;
            }
            const auto older = m_older.find(key);
            if (older == m_older.end()) {
                return nullptr;
            }
            Entry entry = std::move(older->second);
            m_older_byte_count -= entry.byte_count;
            m_older.erase(older);
            m_recent_byte_count += entry.byte_count;
            return &m_recent.emplace(key, std::move(entry)).first->second.value;
        }

        void keep(const Key &key, const Value &value, std::size_t value_byte_count) {
            const std::size_t byte_count = byte_count_of(key) + value_byte_count;
            // A drawing that makes this much, or never ends, forgets as it goes.
            if (m_new_byte_count > 0 && m_new_byte_count + byte_count > MostNewBytesInADrawing) {
                end_generation();
            }
            m_recent_byte_count += byte_count;
            m_new_byte_count += byte_count;
            m_recent.insert_or_assign(key, Entry{value, byte_count});
        }

        // Ends the recent generation when more than `max_new_byte_count` bytes of new values
        // were kept in it.
        void end_drawing(std::size_t max_new_byte_count) {
            if (m_new_byte_count > max_new_byte_count) {
                end_generation();
            }
        }

        std::size_t byte_count() const { return m_recent_byte_count + m_older_byte_count; }

        void clear() {
            m_recent.clear();
            m_older.clear();
            m_new_byte_count = 0;
            m_recent_byte_count = 0;
            m_older_byte_count = 0;
        }

    private:
        struct Entry {
            Value value;
            std::size_t byte_count = 0;
        };
        using Entries = std::unordered_map<Key, Entry, KeyHash, KeyEqual>;

        // A generation never keeps more bytes of new values than this, even within one
        // drawing: ten times what the first drawing of a window that fills a 5K screen makes.
        static constexpr std::size_t MostNewBytesInADrawing = 256 * 1024 * 1024;

        void end_generation() {
            m_older = std::move(m_recent);
            m_older_byte_count = m_recent_byte_count;
            m_recent = Entries();
            m_recent_byte_count = 0;
            m_new_byte_count = 0;
        }

        // How many bytes of new values the recent generation has kept: those moved from the
        // older one do not count.
        std::size_t m_new_byte_count = 0;
        Entries m_recent;
        Entries m_older;
        std::size_t m_recent_byte_count = 0;
        std::size_t m_older_byte_count = 0;
    };

    Generations<std::vector<QPainterPath>> m_paths;
    // Apart from the paths: cut again, pieces cost less than paths made again.
    Generations<std::vector<QPainterPath>> m_pieces;
    Generations<QImage> m_washes;
    std::size_t m_made_count = 0;
};

}  // namespace hpq
