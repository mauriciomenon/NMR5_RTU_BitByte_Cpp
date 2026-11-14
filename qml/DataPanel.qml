import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: panel
    property string title: ""
    property string note: ""
    property var headers: []
    property var keys: []
    property var widths: []
    property var rows: []
    property int indexWidth: 28
    property var columnWidths: []
    property int sortColumn: -1
    property bool sortAscending: true
    property int selectedRow: -1
    property int selectedColumn: -1
    property string selectedText: ""
    spacing: 8

    onWidthsChanged: recalculateColumnWidths()
    Component.onCompleted: recalculateColumnWidths()

    function recalculateColumnWidths() {
        if (typeof tableFrame === "undefined") {
            return
        }

        var total = 0
        for (var i = 0; i < widths.length; i += 1) {
            total += Number(widths[i])
        }

        var nextWidths = []
        var used = 0
        var available = Math.max(0, tableFrame.width - indexWidth)

        for (var columnIndex = 0; columnIndex < widths.length; columnIndex += 1) {
            if (total <= 0) {
                nextWidths.push(0)
            } else if (columnIndex === widths.length - 1) {
                nextWidths.push(Math.max(0, available - used))
            } else {
                var calculatedWidth = Math.max(0, Math.floor(available * Number(widths[columnIndex]) / total))
                nextWidths.push(calculatedWidth)
                used += calculatedWidth
            }
        }

        columnWidths = nextWidths
    }

    function columnPixelWidth(columnIndex) {
        if (columnIndex >= columnWidths.length) {
            return 0
        }
        return columnWidths[columnIndex]
    }

    // Sort key with a total order: numbers (rank 0) < text (rank 1) < empty (rank 2).
    // The V4 engine ignores the localeCompare options argument, so {numeric: true} is not usable.
    function comparableValue(row, columnIndex) {
        var key = keys[columnIndex] || ""
        var text = row && key.length > 0 && row[key] !== undefined ? String(row[key]).trim() : ""
        if (text.length === 0) {
            return { rank: 2, value: "" }
        }

        var numeric = Number(text.replace(",", "."))
        return Number.isFinite(numeric)
            ? { rank: 0, value: numeric }
            : { rank: 1, value: text.toLocaleLowerCase() }
    }

    function sortedRows() {
        var nextRows = rows ? rows.slice(0) : []
        if (sortColumn < 0) {
            return nextRows
        }

        var direction = sortAscending ? 1 : -1
        nextRows.sort(function(left, right) {
            var leftKey = comparableValue(left, sortColumn)
            var rightKey = comparableValue(right, sortColumn)
            if (leftKey.rank === 2 || rightKey.rank === 2) {
                // Empty cells stay last in both directions.
                return leftKey.rank - rightKey.rank
            }
            if (leftKey.rank !== rightKey.rank) {
                return direction * (leftKey.rank - rightKey.rank)
            }
            if (leftKey.rank === 0) {
                return direction * (leftKey.value - rightKey.value)
            }
            return direction * leftKey.value.localeCompare(rightKey.value)
        })
        return nextRows
    }

    function clearSelection() {
        selectedRow = -1
        selectedColumn = -1
        selectedText = ""
    }

    onRowsChanged: clearSelection()

    function toggleSort(columnIndex) {
        if (sortColumn === columnIndex) {
            sortAscending = !sortAscending
        } else {
            sortColumn = columnIndex
            sortAscending = true
        }
        clearSelection()
    }

    function copySelection() {
        if (selectedText.length > 0) {
            tables.copyText(selectedText)
        }
    }

    Button {
        text: parent.title
        Layout.fillWidth: true
        Layout.preferredHeight: 28
    }

    Rectangle {
        id: tableFrame
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.colors.tableBg
        border.color: Theme.colors.tableBorder
        onWidthChanged: panel.recalculateColumnWidths()

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Row {
                Layout.fillWidth: true
                height: 32

                Rectangle {
                    width: panel.indexWidth
                    height: parent.height
                    color: Theme.colors.tableHeaderBg
                    border.color: Theme.colors.tableHeaderBorder
                }

                Repeater {
                    model: headers.length
                    Rectangle {
                        property int columnIndex: index
                        width: panel.columnPixelWidth(index)
                        height: 32
                        color: Theme.colors.tableHeaderBg
                        border.color: Theme.colors.tableHeaderBorder

                        Text {
                            anchors.fill: parent
                            anchors.leftMargin: 4
                            anchors.rightMargin: 4
                            text: headers[index] + (panel.sortColumn === index ? (panel.sortAscending ? " ^" : " v") : "")
                            color: Theme.colors.text
                            font.pixelSize: 10
                            minimumPixelSize: 8
                            fontSizeMode: Text.HorizontalFit
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideNone
                            clip: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: panel.toggleSort(parent.columnIndex)
                        }
                    }
                }
            }

            ListView {
                id: listView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: panel.sortedRows()
                focus: true

                Shortcut {
                    sequences: [StandardKey.Copy]
                    // Two panels share this sequence; only the focused one may own it.
                    enabled: listView.activeFocus
                    onActivated: panel.copySelection()
                }

                delegate: Row {
                    id: rowDelegate
                    required property int index
                    required property var modelData
                    width: ListView.view.width
                    height: 28

                    Rectangle {
                        width: panel.indexWidth
                        height: 28
                        color: Theme.colors.tableHeaderBg
                        border.color: Theme.colors.tableHeaderBorder

                        Text {
                            anchors.centerIn: parent
                            text: index + 1
                            color: Theme.colors.text
                            font.pixelSize: 10
                            font.bold: true
                        }
                    }

                    Repeater {
                        model: headers.length
                        Rectangle {
                            property int columnIndex: index
                            property string columnKey: keys[columnIndex] || ""
                            property string cellText: rowDelegate.modelData && columnKey.length > 0
                                && rowDelegate.modelData[columnKey] !== undefined
                                ? String(rowDelegate.modelData[columnKey])
                                : ""
                            width: panel.columnPixelWidth(columnIndex)
                            height: 28
                            color: panel.selectedRow === rowDelegate.index && panel.selectedColumn === columnIndex
                                ? Theme.colors.activeBg
                                : (rowDelegate.index % 2 === 0) ? Theme.colors.rowEven : Theme.colors.rowOdd

                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 4
                                verticalAlignment: Text.AlignVCenter
                                text: parent.cellText
                                color: panel.selectedRow === rowDelegate.index && panel.selectedColumn === parent.columnIndex
                                    ? Theme.colors.activeText
                                    : Theme.colors.text
                                font.pixelSize: 12
                                minimumPixelSize: 9
                                fontSizeMode: Text.HorizontalFit
                                elide: Text.ElideNone
                                clip: true
                            }

                            MouseArea {
                                anchors.fill: parent
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                onClicked: {
                                    panel.selectedRow = rowDelegate.index
                                    panel.selectedColumn = parent.columnIndex
                                    panel.selectedText = parent.cellText
                                    listView.forceActiveFocus()
                                    if (mouse.button === Qt.RightButton) {
                                        panel.copySelection()
                                    }
                                }
                                onDoubleClicked: panel.copySelection()
                            }
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AlwaysOn
                    width: 8
                    contentItem: Rectangle {
                        implicitWidth: 6
                        radius: 3
                        color: listView.contentHeight > listView.height + 1 ? Theme.colors.scrollbar : Theme.colors.tableBg
                    }
                    background: Rectangle {
                        color: Theme.colors.tableBg
                    }
                }
            }
        }
    }

    Label {
        objectName: "tableNote"
        visible: panel.note.length > 0
        text: panel.note
        wrapMode: Text.WordWrap
        color: Theme.colors.text
        Layout.fillWidth: true
    }
}
