import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: panel
    property string title: ""
    property string note: ""
    property var headers: []
    property var keys: []
    property var rows: []
    // Rows the column widths are measured on; the windows pass every row, so a search keeps the widths.
    property var sizeRows: rows
    property int indexWidth: 28
    property string groupMarkKey: ""
    // Each column is as wide as its widest text (title or any cell, conductor rows included), so nothing is
    // cut; spare width is shared out in proportion. A narrower panel scrolls sideways instead of cutting.
    readonly property var naturalWidths: measureColumns()
    readonly property int naturalWidth: indexWidth + naturalWidths.reduce(function(a, b) { return a + b }, 0)
        + scrollBarWidth
    readonly property var columnWidths: fitColumns(naturalWidths, tableFrame.width)
    readonly property int tableWidth: indexWidth + columnWidths.reduce(function(a, b) { return a + b }, 0)
    readonly property int scrollBarWidth: 10
    property int sortColumn: -1
    property bool sortAscending: true
    property int selectedRow: -1
    property int selectedColumn: -1
    property string selectedText: ""
    // Selected rows as a set { rowIndex: true }; selectedRow/selectedColumn is the cell of "Copiar valor".
    property var selectedRows: ({})
    readonly property int selectedCount: Object.keys(selectedRows).length
    property int anchorRow: -1
    property var expandedGroups: ({})
    // Emitted when the user selects in this panel, so the window knows which table "Editar" acts on.
    signal activated()
    readonly property var displayed: displayRows()
    // REGRA_VISUAL: numbers right, ranges and short codes centered, text left; the header follows its column.
    readonly property var columnAligns: tables.columnAlignments(sizeRows, keys)
    function columnAlign(columnIndex) {
        return columnAligns[columnIndex] || Text.AlignLeft
    }
    spacing: 8

    FontMetrics {
        id: cellMetrics
        font.pixelSize: 12
    }

    FontMetrics {
        id: headerMetrics
        font.pixelSize: 12
        font.bold: true
    }

    function measureColumns() {
        var all = []
        for (var r = 0; r < (sizeRows ? sizeRows.length : 0); r += 1) {
            all.push(sizeRows[r])
            all = all.concat(sizeRows[r].children || [])
        }
        // The cell text has 6 + 8 px of margin; a few more keep it off the cell border.
        var padding = 18
        return keys.map(function(key, column) {
            // Room for the sort mark (" ^") in the title and the open/closed mark of a group row.
            var widest = headerMetrics.advanceWidth(headers[column] + " ^")
            var mark = key === groupMarkKey ? cellMetrics.advanceWidth("▾ ") : 0
            for (var i = 0; i < all.length; i += 1) {
                var value = all[i][key]
                if (value !== undefined) {
                    widest = Math.max(widest, cellMetrics.advanceWidth(String(value)) + (all[i].children ? mark : 0))
                }
            }
            return Math.ceil(widest) + padding
        })
    }

    function fitColumns(natural, frameWidth) {
        var total = natural.reduce(function(a, b) { return a + b }, 0)
        var spare = Math.floor(frameWidth - indexWidth - scrollBarWidth - total)
        if (spare <= 0 || total <= 0) {
            return natural
        }
        var used = 0
        var fitted = natural.map(function(width) {
            var extra = Math.floor(spare * width / total)
            used += extra
            return width + extra
        })
        fitted[fitted.length - 1] += spare - used
        return fitted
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
        // The rows below the group move: keep only the group row selected.
        var only = {}
        only[selectedRow] = true
        selectedRows = only
        anchorRow = selectedRow
        expandedGroups = next
        listView.contentY = position
    }

    // mode: "one" selects only this row, "toggle" adds or removes it (Ctrl), "range" selects from the
    // last clicked row to this one (Shift), "keep" moves the cell and leaves the selected rows alone.
    function selectCell(rowIndex, columnIndex, mode) {
        var row = displayed[rowIndex]
        if (!row) {
            return
        }
        var next = {}
        if (mode === "range" && anchorRow >= 0) {
            for (var i = Math.min(anchorRow, rowIndex); i <= Math.max(anchorRow, rowIndex); i += 1) {
                next[i] = true
            }
        } else if (mode === "toggle") {
            next = Object.assign({}, selectedRows)
            if (next[rowIndex]) {
                delete next[rowIndex]
            } else {
                next[rowIndex] = true
            }
            anchorRow = rowIndex
        } else if (mode === "keep") {
            next = selectedRows
        } else {
            next[rowIndex] = true
            anchorRow = rowIndex
        }
        selectedRows = next
        selectedRow = rowIndex
        selectedColumn = Math.max(0, columnIndex)
        var value = row[keys[selectedColumn]]
        selectedText = value === undefined ? "" : String(value)
        listView.positionViewAtIndex(rowIndex, ListView.Contain)
        activated()
    }

    function selectAll() {
        var next = {}
        for (var i = 0; i < displayed.length; i += 1) {
            next[i] = true
        }
        selectedRows = next
        if (selectedRow < 0) {
            selectCell(0, 0, "keep")
        }
        activated()
    }

    function clearSelection() {
        selectedRow = -1
        selectedColumn = -1
        selectedText = ""
        selectedRows = ({})
        anchorRow = -1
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

    function copyValue() {
        if (selectedText.length > 0) {
            tables.copyText(selectedText)
        }
    }

    // Selected rows in the order shown, cells separated by TAB; withHeader puts the column titles first.
    function copyRows(withHeader) {
        var picked = Object.keys(selectedRows).map(Number).sort(function(a, b) { return a - b })
            .map(function(rowIndex) { return displayed[rowIndex] })
        if (picked.length > 0) {
            tables.copyText(tables.rowsText(picked, keys, withHeader ? headers : []))
        }
    }

    // Ctrl+C: the value of the cell; with more than one row selected, the rows.
    function copySelection() {
        if (selectedCount > 1) {
            copyRows(false)
        } else {
            copyValue()
        }
    }

    CopyMenu {
        id: contextMenu
        target: panel
    }

    // Title of the table; a click takes the keyboard focus to it and goes back to its first row.
    Button {
        text: parent.title
        Layout.fillWidth: true
        Layout.preferredHeight: 28
        onClicked: {
            listView.forceActiveFocus()
            listView.positionViewAtBeginning()
            listView.contentX = listView.originX
        }
    }

    Rectangle {
        id: tableFrame
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.colors.tableBg
        border.color: Theme.colors.tableBorder

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                clip: true

                // Scrolls sideways with the rows.
                Row {
                    x: listView.originX - listView.contentX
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
                                anchors.leftMargin: 6
                                anchors.rightMargin: 8
                                text: headers[index] + (panel.sortColumn === index ? (panel.sortAscending ? " ^" : " v") : "")
                                color: Theme.colors.text
                                font.pixelSize: 12
                                font.bold: true
                                horizontalAlignment: panel.columnAlign(index)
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
            }

            ListView {
                id: listView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: panel.displayed
                focus: true
                activeFocusOnTab: true
                // Wider than the view only when the panel is narrower than the columns: then it scrolls sideways.
                contentWidth: Math.max(width, panel.tableWidth + panel.scrollBarWidth)
                flickableDirection: contentWidth > width + 1 ? Flickable.HorizontalAndVerticalFlick : Flickable.VerticalFlick
                boundsBehavior: Flickable.StopAtBounds

                Keys.onPressed: function(event) {
                    var down = event.key === Qt.Key_Down
                    if (down || event.key === Qt.Key_Up) {
                        panel.selectCell(
                            Math.max(0, Math.min(panel.displayed.length - 1, panel.selectedRow + (down ? 1 : -1))),
                            panel.selectedColumn,
                            (event.modifiers & Qt.ShiftModifier) ? "range" : "one")
                        event.accepted = true
                    } else if (event.key === Qt.Key_Menu
                        || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                        // Menu key or Shift+F10: the copy menu, next to the selected row.
                        var rowItem = listView.itemAtIndex(panel.selectedRow)
                        if (rowItem) {
                            contextMenu.popup(rowItem, 0, rowItem.height)
                        } else {
                            contextMenu.popup(listView)
                        }
                        event.accepted = true
                    } else if (event.key === Qt.Key_C
                        && (event.modifiers & Qt.ControlModifier) && (event.modifiers & Qt.ShiftModifier)) {
                        panel.copyRows(false)
                        event.accepted = true
                    } else if (event.matches(StandardKey.SelectAll)) {
                        panel.selectAll()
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
                    width: Math.max(ListView.view.width, panel.tableWidth)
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
                            font.pixelSize: 12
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
                            Accessible.role: Accessible.Cell
                            Accessible.name: cellText
                            // Same as a plain left click, so assistive tools can select a cell and open a group.
                            Accessible.onPressAction: {
                                panel.selectCell(rowDelegate.index, columnIndex, "one")
                                panel.toggleGroup(rowDelegate.modelData)
                            }
                            // Selected rows take the active colors; the cell of "Copiar valor" also gets a frame.
                            readonly property bool rowSelected: !!panel.selectedRows[rowDelegate.index]
                            border.color: panel.selectedRow === rowDelegate.index && panel.selectedColumn === columnIndex
                                ? Theme.colors.accent : "transparent"
                            color: rowSelected ? Theme.colors.activeBg
                                : rowHover.hovered ? Theme.colors.tableHeaderBg
                                : rowDelegate.modelData.child ? Theme.colors.readOnlyBg
                                : (rowDelegate.index % 2 === 0) ? Theme.colors.rowEven : Theme.colors.rowOdd

                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 8
                                verticalAlignment: Text.AlignVCenter
                                horizontalAlignment: panel.columnAlign(parent.columnIndex)
                                // The open/closed mark of a group row sits on the cell of groupMarkKey (the pair range).
                                text: (rowDelegate.isGroup && parent.columnKey === panel.groupMarkKey
                                    ? (rowDelegate.isOpen ? "\u25be " : "\u25b8 ") : "") + parent.cellText
                                color: parent.rowSelected ? Theme.colors.activeText : Theme.colors.text
                                font.pixelSize: 12
                                elide: Text.ElideNone
                                clip: true
                            }

                            MouseArea {
                                anchors.fill: parent
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                onClicked: function(mouse) {
                                    listView.forceActiveFocus()
                                    if (mouse.button === Qt.RightButton) {
                                        // A right click on a selected row keeps the rows, so the menu copies them all.
                                        panel.selectCell(rowDelegate.index, parent.columnIndex,
                                            panel.selectedRows[rowDelegate.index] ? "keep" : "one")
                                        contextMenu.popup()
                                    } else if (mouse.modifiers & Qt.ShiftModifier) {
                                        panel.selectCell(rowDelegate.index, parent.columnIndex, "range")
                                    } else if (mouse.modifiers & Qt.ControlModifier) {
                                        panel.selectCell(rowDelegate.index, parent.columnIndex, "toggle")
                                    } else {
                                        panel.selectCell(rowDelegate.index, parent.columnIndex, "one")
                                        panel.toggleGroup(rowDelegate.modelData)
                                    }
                                }
                                onDoubleClicked: panel.copyValue()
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

                ScrollBar.horizontal: ScrollBar {
                    // Only when the columns are wider than the panel (a 1 px rounding is not "wider").
                    policy: listView.contentWidth > listView.width + 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                    height: 8
                    contentItem: Rectangle {
                        implicitHeight: 6
                        radius: 3
                        color: Theme.colors.scrollbar
                    }
                }
            }
        }
    }

    // The wrapped note gets its height from its own width, so the layout keeps room for every line.
    Item {
        visible: panel.note.length > 0
        Layout.fillWidth: true
        Layout.preferredHeight: noteLabel.contentHeight

        Label {
            id: noteLabel
            objectName: "tableNote"
            width: parent.width
            text: panel.note
            wrapMode: Text.WordWrap
            color: Theme.colors.text
        }
    }
}
