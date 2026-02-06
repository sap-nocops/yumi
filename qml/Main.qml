/*
 * Copyright (C) 2024  Lorenzo Torracchi
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * yumi is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

import QtQuick 2.12
import Lomiri.Components 1.3
//import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3
import Qt.labs.settings 1.0

import Assistant 1.0
import AudioRecorder 1.0

MainView {
    id: root
    objectName: 'mainView'
    applicationName: 'yumi.sap'
    automaticOrientation: true

    width: units.gu(45)
    height: units.gu(75)

    AudioRecorder {
        id: recorder

        onError: {
            console.log(errorMessage)
        }
    }

    Page {
        id: page
        property bool recording: false
        anchors.fill: parent

        header: PageHeader {
            id: header
            title: i18n.tr('Yumi')
        }

        ColumnLayout {
            spacing: units.gu(1)
            anchors {
                top: header.bottom
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            Image {
                id: img
                source: "../assets/yumi.svg"
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredHeight: (parent.height > parent.width) ? (parent.width - units.gu(8)) * (1052/744) : parent.height - units.gu(16)
                Layout.preferredWidth: (parent.height > parent.width) ? (parent.width - units.gu(8)) : (parent.height - units.gu(16)) * (744/1052)
                MouseArea {
                    anchors.fill: parent

                    onClicked: {
                        if (!page.recording) {
                            console.log('start recording...');
                            recorder.record();
                            //Assistant.start();
                        } else {
                            recorder.stop();
                            //Assistant.stop();
                            console.log('stop recording');
                        }
                        page.recording = !page.recording;
                    }
                }
            }

            Label {
                text: page.recording ? 'Recording' : ''

                font.pixelSize: 50
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }
}
