import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: root
    color: "#eaf1ec"

    property int concept: 0
    property int previewState: 0 // 0: results, 1: searching, 2: empty
    property string selected: ""
    readonly property color ink: "#2d5a2d"
    readonly property color accent: "#21a69b"
    readonly property var robots: [
        { name: "Zowi", suffix: "41:0E" },
        { name: "Zowi", suffix: "41:0F" },
        { name: "Luna", suffix: "41:10" }
    ]

    function choose(name, suffix) {
        selected = name + " · " + suffix
    }

    function retry() {
        selected = ""
        previewState = 1
        searchTimer.restart()
    }

    Component.onCompleted: {
        if (typeof PreviewStep !== "undefined" && PreviewStep >= 0) {
            concept = Math.min(2, Math.floor(PreviewStep / 10))
            previewState = Math.min(2, PreviewStep % 10)
        }
    }

    Timer {
        id: searchTimer
        interval: 1800
        onTriggered: root.previewState = 0
    }

    component PreviewButton: Button {
        id: button
        property bool active: false
        implicitHeight: 34
        implicitWidth: label.implicitWidth + 26
        contentItem: Text {
            id: label
            text: button.text
            color: button.active ? "#ffffff" : root.ink
            font.pixelSize: 12
            font.bold: button.active
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 17
            color: button.active ? root.accent : (button.down ? "#d9eee8" : "#ffffff")
            border.color: button.active ? root.accent : "#cbded2"
        }
    }

    component ActionButton: Button {
        id: button
        implicitWidth: 140
        implicitHeight: 40
        contentItem: Text {
            text: button.text
            color: "#ffffff"
            font.pixelSize: 13
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 20
            color: button.down ? "#17736c" : root.accent
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: ["1 · Tarjetas", "2 · Lista", "3 · Zowi protagonista"]
                PreviewButton {
                    text: modelData
                    active: root.concept === index
                    onClicked: {
                        root.concept = index
                        root.selected = ""
                    }
                }
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: ["Con resultados", "Buscando", "Sin resultados"]
                PreviewButton {
                    text: modelData
                    active: root.previewState === index
                    onClicked: {
                        searchTimer.stop()
                        root.previewState = index
                        root.selected = ""
                    }
                }
            }
            Text {
                text: "Vista previa · robots simulados"
                color: "#60786a"
                font.pixelSize: 12
                topPadding: 8
                leftPadding: 8
            }
        }

        Rectangle {
            id: stage
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f4f9f4"
            radius: 18
            clip: true

            ScrollView {
                anchors.fill: parent
                anchors.margins: 16
                contentWidth: availableWidth
                clip: true

                ColumnLayout {
                    width: parent.width
                    spacing: 14

                    Item {
                        Layout.fillWidth: true
                        implicitHeight: 46

                        Text {
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            text: "‹  Atrás"
                            font.pixelSize: 14
                            font.bold: true
                            color: root.ink
                        }
                        Text {
                            anchors.centerIn: parent
                            width: Math.max(0, parent.width - 140)
                            text: root.previewState === 1 ? "Buscando Zowis..."
                                  : root.previewState === 2 ? "No encuentro ningún Zowi"
                                  : "Elige tu Zowi"
                            color: root.ink
                            font.pixelSize: 24
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.previewState === 1 ? "Esto puede tardar unos segundos."
                              : root.previewState === 2 ? "Comprueba que está encendido y cerca."
                              : "Elige el robot al que quieres conectarte."
                        color: "#60786a"
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Loader {
                        Layout.fillWidth: true
                        sourceComponent: root.concept === 0 ? cardsConcept
                                         : root.concept === 1 ? listConcept : heroConcept
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: root.selected !== ""
                        text: "Has elegido " + root.selected + ". Aquí continuarías al emparejamiento."
                        color: root.ink
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }

    component RobotIcon: Image {
        source: "qrc:/images/android/zowi_connected_icon.png"
        fillMode: Image.PreserveAspectFit
        sourceSize.width: 96
        sourceSize.height: 96
    }

    component EmptyState: ColumnLayout {
        spacing: 12
        Item { Layout.fillHeight: true }
        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: root.previewState === 1
            visible: running
            implicitWidth: 48
            implicitHeight: 48
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.previewState === 1 ? "Buscando cerca..." : "Enciende tu Zowi y vuelve a intentarlo."
            color: root.ink
            font.pixelSize: 15
        }
        ActionButton {
            Layout.alignment: Qt.AlignHCenter
            visible: root.previewState === 2
            text: "Buscar otra vez"
            onClicked: root.retry()
        }
        Item { Layout.fillHeight: true }
    }

    Component {
        id: cardsConcept
        ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                text: "ZOWIS ENCONTRADOS"
                visible: root.previewState === 0
                color: "#748c7d"
                font.pixelSize: 11
                font.bold: true
                font.letterSpacing: 1
                horizontalAlignment: Text.AlignHCenter
            }
            Flow {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 720)
                spacing: 12
                visible: root.previewState === 0
                Repeater {
                    model: root.robots
                    Rectangle {
                        width: Math.max(150, Math.min(220, (parent.width - 24) / 3))
                        height: 210
                        radius: 18
                        color: "#ffffff"
                        border.color: "#dcebe1"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4
                            RobotIcon {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 66
                                Layout.preferredHeight: 66
                            }
                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: modelData.name
                                color: root.ink
                                font.pixelSize: 19
                                font.bold: true
                            }
                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: "ID · " + modelData.suffix
                                color: "#72877a"
                                font.pixelSize: 12
                            }
                            Item { Layout.fillHeight: true }
                            ActionButton {
                                Layout.alignment: Qt.AlignHCenter
                                text: "Elegir"
                                onClicked: root.choose(modelData.name, modelData.suffix)
                            }
                        }
                    }
                }
            }
            EmptyState {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 500)
                Layout.preferredHeight: 230
                visible: root.previewState !== 0
            }
        }
    }

    Component {
        id: listConcept
        ColumnLayout {
            spacing: 10
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 620)
                Layout.preferredHeight: listColumn.implicitHeight
                radius: 16
                color: "#ffffff"
                border.color: "#dcebe1"
                visible: root.previewState === 0

                Column {
                    id: listColumn
                    width: parent.width
                    Repeater {
                        model: root.robots
                        delegate: Button {
                            id: rowButton
                            width: listColumn.width
                            height: 72
                            background: Rectangle {
                                radius: 14
                                color: rowButton.hovered ? "#eaf5ea" : "transparent"
                            }
                            contentItem: RowLayout {
                                spacing: 14
                                RobotIcon { Layout.preferredWidth: 46; Layout.preferredHeight: 46 }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text { text: modelData.name; color: root.ink; font.pixelSize: 16; font.bold: true }
                                    Text { text: "ID · " + modelData.suffix; color: "#72877a"; font.pixelSize: 12 }
                                }
                                Text { text: "Elegir  ›"; color: root.accent; font.pixelSize: 15; font.bold: true }
                            }
                            onClicked: root.choose(modelData.name, modelData.suffix)
                        }
                    }
                }
            }
            EmptyState {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 500)
                Layout.preferredHeight: 230
                visible: root.previewState !== 0
            }
        }
    }

    Component {
        id: heroConcept
        ColumnLayout {
            spacing: 12
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 700)
                Layout.preferredHeight: 142
                radius: 18
                color: "#dff3ea"
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 20
                    Rectangle {
                        Layout.preferredWidth: 145
                        Layout.preferredHeight: 110
                        radius: 14
                        color: "#ffda00"
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: "qrc:/images/android/zowi_found_image.png"
                            fillMode: Image.PreserveAspectCrop
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Text {
                            text: root.previewState === 1 ? "¡Estoy buscando!"
                                  : root.previewState === 2 ? "¡Probemos otra vez!"
                                  : "¡Aquí estamos!"
                            color: root.ink
                            font.pixelSize: 20
                            font.bold: true
                        }
                        Text {
                            Layout.fillWidth: true
                            text: root.previewState === 1 ? "Un momento, por favor."
                                  : root.previewState === 2 ? "Asegúrate de que tu Zowi está encendido."
                                  : "Selecciona tu Zowi para continuar."
                            color: "#60786a"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
            Flow {
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 700)
                spacing: 8
                visible: root.previewState === 0
                Repeater {
                    model: root.robots
                    PreviewButton {
                        text: modelData.name + " · " + modelData.suffix + "  ›"
                        onClicked: root.choose(modelData.name, modelData.suffix)
                    }
                }
            }
            BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 48
                implicitHeight: 48
                running: root.previewState === 1
                visible: running
            }
            ActionButton {
                Layout.alignment: Qt.AlignHCenter
                visible: root.previewState === 2
                text: "Buscar otra vez"
                onClicked: root.retry()
            }
        }
    }
}
