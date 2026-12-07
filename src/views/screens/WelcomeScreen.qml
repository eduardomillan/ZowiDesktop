// WelcomeScreen: Entry screen with two options:
// Start the pairing wizard or learn more on the project website.
import QtQuick 2.15
import QtQuick.Controls 2.15
import "../components"

Rectangle {
    id: welcome
    property string screenName: "WelcomeScreen"

    color: Theme.bgApp

    signal startWizard()
    signal knowMoreClicked()


    function tr(source) { return Translator.translate("WelcomeScreen.qml", source) }

    Column {
        anchors.centerIn: parent
        spacing: 20

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: Config.get("start_image")
            sourceSize.width: 180
            sourceSize.height: 180
            fillMode: Image.PreserveAspectFit
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: tr("zowi")
            color: Theme.primary
            font.pixelSize: 36
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: tr("tagline")
            color: Theme.primary
            font.pixelSize: 16
            opacity: 0.8
        }

        Item { width: 1; height: 10 }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 20

            HandButton {
                id: startButton
                implicitWidth: 200
                height: 56
                text: Config.btn("🚀", tr("start"))

                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 18
                    font.bold: true
                    color: Theme.textInverse
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 28
                    color: startButton.pressed ? Theme.accentPressed : Theme.accent
                }

                onClicked: welcome.startWizard()
            }

            HandButton {
                id: knowMoreButton
                implicitWidth: 200
                height: 56
                text: Config.btn("ℹ️", tr("learn_more"))

                contentItem: Text {
                    text: parent.text
                    font.pixelSize: 14
                    font.bold: true
                    color: Theme.primary
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    opacity: 0.8
                }

                background: Rectangle {
                    radius: 28
                    color: "transparent"
                    border.color: Theme.primary
                    border.width: 2
                    opacity: 0.5
                }

                onClicked: welcome.knowMoreClicked()
            }
        }
    }
}
