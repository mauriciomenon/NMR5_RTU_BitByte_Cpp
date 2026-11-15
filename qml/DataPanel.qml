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
    property string groupMarkKey: ""
    property var columnWidths: []
    property int sortColumn: -1
    property bool sortAscending: true
    property int selectedRow: -1
    property int selectedColumn: -1
    property string selectedText: ""
    property var expandedGroups: ({})
    readonly property var displayed: displayRows()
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

    // Rows shown: a row with "children" (cable groups) is followed by them, as table rows, while it is open.
    function displayRows() {
        var sorted = sortedRows()
        for (var i = 0; i < sorted.length; i += 1) {
            sorted[i].rowLabel = String(i + 1)
        }
        return tables.expandedRows(sorted, expandedGroups)
    }

    function toggleGroup(row) {
        if (!row || !row.children) {
            return
        }
        var next = Object.assign({}, expandedGroups)
        next[row.text] = !next[row.text]
        // A new model sends the list back to the top; keep the group row where the user clicked it.
        var position = listView.contentY
        expandedGroups = next
        listView.contentY = position
    }

    function selectRow(rowIndex) {
        var row = displayed[rowIndex]
        if (!row) {
            return
        }
        selectedRow = rowIndex
        selectedColumn = Math.max(0, selectedColumn)
        var value = row[keys[selectedColumn]]
        selectedText = value === undefined ? "" : String(value)
        listView.positionViewAtIndex(rowIndex, ListView.Contain)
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
                model: panel.displayed
                focus: true
                activeFocusOnTab: true

                Keys.onPressed: function(event) {
                    var down = event.key === Qt.Key_Down
                    if (down || event.key === Qt.Key_Up) {
                        panel.selectRow(Math.max(0, Math.min(panel.displayed.length - 1, panel.selectedRow + (down ? 1 : -1))))
                        event.accepted = true
                    } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                        var row = panel.displayed[panel.selectedRow]
                        if (row && row.children) {
                            panel.toggleGroup(row)
                            event.accepted = true
                        }
                    }
                }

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

                    // A group row (cable table) opens its conductor rows: the whole row is the control.
                    readonly property bool isGroup: !!modelData.children
                    readonly property bool isOpen: isGroup && !!panel.expandedGroups[modelData.text]
                    ToolTip.visible: rowHover.hovered
                    ToolTip.delay: 600
                    ToolTip.text: "Clique (ou Enter/Espaco) para abrir ou fechar os 9 condutores do grupo"

                    HoverHandler {
                        id: rowHover
                        enabled: rowDelegate.isGroup
                        cursorShape: Qt.PointingHandCursor
                    }

                    Rectangle {
                        width: panel.indexWidth
                        height: 28
                        color: Theme.colors.tableHeaderBg
                        border.color: Theme.colors.tableHeaderBorder

                        Text {
                            anchors.centerIn: parent
                            text: rowDelegate.modelData.child ? "" : rowDelegate.modelData.rowLabel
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
                                : rowHover.hovered ? Theme.colors.tableHeaderBg
                                : rowDelegate.modelData.child ? Theme.colors.readOnlyBg
                                : (rowDelegate.index % 2 === 0) ? Theme.colors.rowEven : Theme.colors.rowOdd

                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 4
                                verticalAlignment: Text.AlignVCenter
                                // The open/closed mark of a group row sits on the cell of groupMarkKey (the pair range).
                                text: (rowDelegate.isGroup && parent.columnKey === panel.groupMarkKey
                                    ? (rowDelegate.isOpen ? "\u25be " : "\u25b8 ") : "") + parent.cellText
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
                                onClicked: function(mouse) {
                                    panel.selectedRow = rowDelegate.index
                                    panel.selectedColumn = parent.columnIndex
                                    panel.selectedText = parent.cellText
                                    listView.forceActiveFocus()
                                    if (mouse.button === Qt.LeftButton) {
                                        panel.toggleGroup(rowDelegate.modelData)
                                    } else {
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
