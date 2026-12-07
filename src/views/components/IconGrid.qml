import QtQuick 2.15

// IconGrid: a centred grid of icon cells that grows and shrinks with its area,
// laid out like the project tiles of the Home screen. It tries every number of
// columns and keeps the one that allows the biggest icon (at most `maxIcon`), so
// the whole set always fits without scrolling; rows are filled from the left and
// the last row is centred under the others.
//
// The delegate is a Component whose root is an Item sized `cellW` x `cellH`; it
// gets `modelData` and `index` (global) and should size its icon with `iconSize`:
//
//   IconGrid { id: grid; model: root.options
//              delegate: Item { width: grid.cellW; height: grid.cellH ... } }
Item {
    id: g

    property var model: []
    property Component delegate
    property real maxIcon: 90
    // A cell is `cellRatioW` icons wide and `cellRatioH` icons tall: the icon, its
    // label underneath and the gap between cells.
    property real cellRatioW: 1.25
    property real cellRatioH: 1.5

    readonly property int count: model ? model.length : 0

    function iconFor(cols) {
        var rows = Math.ceil(count / cols)
        return Math.min(maxIcon,
                        width / (cols * cellRatioW),
                        height / (rows * cellRatioH))
    }
    readonly property int columns: {
        var best = 1, bestSize = -1
        for (var c = 1; c <= Math.max(1, count); ++c) {
            var s = iconFor(c)
            if (s >= bestSize) { bestSize = s; best = c }   // ties: more columns, fewer rows
        }
        return best
    }
    readonly property int rows: Math.max(1, Math.ceil(count / columns))
    readonly property real iconSize: Math.max(24, iconFor(columns))
    readonly property real cellW: iconSize * cellRatioW
    readonly property real cellH: iconSize * cellRatioH

    Column {
        anchors.centerIn: parent
        spacing: 0

        Repeater {
            model: g.rows

            Row {
                id: gridRow
                readonly property int rowIndex: index
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 0

                Repeater {
                    model: g.model.slice(gridRow.rowIndex * g.columns,
                                         (gridRow.rowIndex + 1) * g.columns)
                    delegate: g.delegate
                }
            }
        }
    }
}
