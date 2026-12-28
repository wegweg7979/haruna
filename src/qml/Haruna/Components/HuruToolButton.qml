/*
 * SPDX-FileCopyrightText: 2026 Haruna contributors
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Controls

import org.kde.kirigami as Kirigami

// Flat 28 px button in the huru house style: a dark panel with a thin accent
// highlight and the Omarchy theme's colours and monospace font.
ToolButton {
    id: root

    property bool active: false
    property int iconSize: 16

    focusPolicy: Qt.NoFocus
    padding: 0
    implicitHeight: 28
    implicitWidth: Math.max(implicitHeight, contentItem.implicitWidth + 12)

    readonly property bool iconOnly: root.display === AbstractButton.IconOnly || root.text === ""
    readonly property color foreground: (root.active || root.down || root.checked) ? theme.darkBackground
                                                                                 : root.hovered ? theme.brightForeground
                                                                                                : theme.foreground

    icon.width: root.iconSize
    icon.height: root.iconSize
    icon.color: root.foreground

    background: Rectangle {
        radius: 3
        color: (root.active || root.down || root.checked) ? theme.accent : theme.lighterBackground
        border.width: root.hovered || root.visualFocus ? 1 : 0
        border.color: theme.accent
        opacity: root.enabled ? 1 : 0.5
    }

    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: 28
        opacity: root.enabled ? 1 : 0.5

        Row {
            id: row

            anchors.centerIn: parent
            spacing: 5

            Kirigami.Icon {
                width: root.icon.width
                height: root.icon.height
                anchors.verticalCenter: parent.verticalCenter
                source: root.icon.name
                visible: root.icon.name !== ""
                color: root.foreground
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: !root.iconOnly
                text: root.text
                font.family: theme.fontFamily
                font.pixelSize: 11
                color: root.foreground
            }
        }
    }
}
