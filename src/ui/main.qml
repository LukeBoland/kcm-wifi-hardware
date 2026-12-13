import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    implicitWidth: Kirigami.Units.gridUnit * 38
    implicitHeight: Kirigami.Units.gridUnit * 30

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.statusMessage.length > 0
            text: kcm.statusMessage
            type: kcm.statusMessage.startsWith("Failed") ? Kirigami.MessageType.Error : Kirigami.MessageType.Positive
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Wireless Adapter:")
                model: kcm.interfaces
                currentIndex: kcm.interfaces.indexOf(kcm.currentInterface)
                onActivated: (idx) => { kcm.currentInterface = kcm.interfaces[idx] }
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Kernel Driver:")
                text: {
                    const drv = kcm.adapterInfo.driver || i18n("Unknown")
                    const holders = kcm.adapterInfo.holders || []
                    return holders.length > 0 ? drv + " (" + holders.join(", ") + ")" : drv
                }
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Firmware:")
                text: kcm.adapterInfo.firmware || i18n("N/A")
            }

            QQC2.Label {
                Kirigami.FormData.label: i18n("Bus:")
                text: kcm.adapterInfo.busInfo || i18n("N/A")
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Runtime Settings (nl80211)")
            }

            QQC2.Switch {
                Kirigami.FormData.label: i18n("Wi-Fi Power Save:")
                checked: kcm.powerSave
                onToggled: kcm.powerSave = checked
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Driver Parameters")
            }

            Repeater {
                model: kcm.moduleParameters

                RowLayout {
                    Kirigami.FormData.label: "[" + modelData.module + "] " + modelData.name + ":"
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.Switch {
                        visible: modelData.type === "bool"
                        checked: Boolean(modelData.value)
                        onToggled: kcm.setParameterValue(modelData.module, modelData.name, checked)
                    }

                    QQC2.SpinBox {
                        visible: modelData.type === "int" || modelData.type === "uint"
                        from: modelData.type === "uint" ? 0 : -2147483647
                        to: 2147483647
                        value: Number(modelData.value)
                        editable: true
                        onValueModified: kcm.setParameterValue(modelData.module, modelData.name, value)
                    }

                    QQC2.TextField {
                        visible: modelData.type !== "bool" && modelData.type !== "int" && modelData.type !== "uint"
                        text: String(modelData.value)
                        onEditingFinished: kcm.setParameterValue(modelData.module, modelData.name, text)
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: modelData.description
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                        font: Kirigami.Theme.smallFont
                    }
                }
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18n("Save (Apply on Reboot)")
                icon.name: "document-save"
                onClicked: kcm.saveAndApply(false)
            }

            QQC2.Button {
                text: i18n("Save & Reload Driver")
                icon.name: "view-refresh"
                onClicked: kcm.saveAndApply(true)
            }
        }
    }
}
