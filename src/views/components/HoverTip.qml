import QtQuick 2.15
import QtQuick.Controls 2.15

// HoverTip: a small tooltip for the control it sits in. Drop it inside a button
// or image (`HoverTip { text: tr("...") }`); it fills its parent, never takes
// clicks, and shows the text after a short hover. The whole app can switch the
// tooltips off with the `tooltips_enabled` config key (default "true").
Item {
    id: root
    anchors.fill: parent

    property string text: ""
    // Read once: tooltips are a configuration choice, not a run-time toggle.
    readonly property bool tipsOn: (Config.get("tooltips_enabled") || "true").toLowerCase() !== "false"

    HoverHandler { id: hover }

    ToolTip {
        visible: root.tipsOn && root.text !== "" && hover.hovered
        delay: 500
        timeout: 6000
        text: root.text
    }
}
