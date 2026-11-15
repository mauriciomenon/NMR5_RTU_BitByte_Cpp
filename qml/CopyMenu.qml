import QtQuick
import QtQuick.Controls

// Copy actions of one DataPanel: its context menu and the "Editar" menu of the window it is in.
Menu {
    property var target: null
    readonly property bool hasRows: !!target && target.selectedCount > 0
    title: "Editar"

    Action {
        text: "Copiar valor"
        enabled: !!target && target.selectedRow >= 0
        onTriggered: target.copyValue()
    }
    Action {
        text: "Copiar linha"
        enabled: hasRows
        onTriggered: target.copyRows(false)
    }
    Action {
        text: "Copiar linha com cabecalho"
        enabled: hasRows
        onTriggered: target.copyRows(true)
    }
    MenuSeparator {}
    Action {
        text: "Selecionar tudo"
        enabled: !!target && target.displayed.length > 0
        onTriggered: target.selectAll()
    }
}
