import QtQuick 2.15

// Padlock emoticon drawn over a locked button or tile (the parent): centred, its
// size is 50 % of the parent's width and follows it (so it scales with the
// window). The locked thing is dimmed, but the padlock must not be: the parent
// must NOT carry the dimming as its own `opacity` (children inherit it); wrap it
// in a plain Item or dim its parts. Use it as a child with `visible: <locked>`.
Text {
    anchors.centerIn: parent
    text: "\uD83D\uDD12"   // locked padlock
    // An emoji glyph is about 1.17 times wider than its pixel size.
    font.pixelSize: Math.max(8, Math.round(parent.width * 0.5 / 1.17))
}
