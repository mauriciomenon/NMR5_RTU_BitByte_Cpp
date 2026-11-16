import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    // Work area of the screen, less room for the frame and title bar: on a laptop at 125-150% scale or at
    // 1366x768 the window must still fit (the tables scroll sideways, the calculator column scrolls down).
    // A screen not known yet (size 0) does not limit the window.
    readonly property int fitWidth: Screen.width > 0 ? Math.min(Screen.desktopAvailableWidth, Screen.width) - 16 : 100000
    readonly property int fitHeight: Screen.height > 0 ? Math.min(Screen.desktopAvailableHeight, Screen.height) - 40 : 100000
    // Room for the calculators and both tables at their content width; narrower, the tables scroll sideways.
    width: Math.min(fitWidth, Math.max(1170, 312 + 8 + 20 + 24 + rtuPanel.naturalWidth + cablePanel.naturalWidth))
    // Tall enough for the whole calculator column (and the notes under the tables) at the first start.
    height: Math.min(fitHeight, Math.max(900, calcColumn.implicitHeight + 16 + (menuBar ? menuBar.implicitHeight : 0)))
    minimumWidth: Math.min(fitWidth, 980)
    minimumHeight: Math.min(fitHeight, 820)
    visible: true
    title: Qt.application.displayName
    color: Theme.colors.window
    palette.window: Theme.colors.window
    palette.base: Theme.colors.inputBg
    palette.text: Theme.colors.text
    palette.button: Theme.colors.buttonBg
    palette.buttonText: Theme.colors.text
    palette.placeholderText: Theme.colors.mutedText
    palette.highlight: Theme.colors.accent

    property string pointInput: ""
    property string pointResult: "Resultado"
    property string limInf: "4"
    property string limSup: "20"
    property string rangeInf: "0"
    property string rangeSup: "10"
    property string analogMode: backend.analogModeMeasured
    property string analogValue: "5"
    property var analogResult: ({ ok: false, message: "" })
    property string searchDraft: ""
    // Table of the main window that the menu "Editar" copies from: the last one the user selected in.
    property var activePanel: null
    property var analogModeOptions: backend.analogModeOptions()

    Component.onCompleted: {
        Theme.setTheme(backend.savedTheme())
        resetAll()
    }

    Dialog {
        id: aboutDialog
        title: "Sobre"
        modal: true
        width: 480
        standardButtons: Dialog.Ok
        anchors.centerIn: parent

        contentItem: Rectangle {
            color: Theme.colors.window
            implicitWidth: 380
            implicitHeight: aboutColumn.implicitHeight + 32
            radius: 6

            ColumnLayout {
                id: aboutColumn
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: aboutAppName
                    color: Theme.colors.text
                    font.pixelSize: 16
                    font.bold: true
                }
                // Same order and wording in the Java, Python and C++ apps.
                Text {
                    Layout.fillWidth: true
                    text: "Versao " + aboutAppVersion + " - " + aboutBuild
                    color: Theme.colors.text
                }
                Text {
                    Layout.fillWidth: true
                    text: "Conversao BitByte/PTNO, calculadora analogica, UTRs e cabos do SCADA NMR5."
                    color: Theme.colors.text
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: "Qt " + aboutQtVersion + " (QML), " + aboutCppStandard
                    color: Theme.colors.text
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: "Autor: " + aboutAuthor
                    color: Theme.colors.text
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: "Codigo: " + aboutRepoUrl
                    color: Theme.colors.text
                    wrapMode: Text.WrapAnywhere
                }
                Item {
                    Layout.fillHeight: true
                }
            }
        }
    }

    // Channel/protocol table: opened only from the menu "Tabelas", never part of the main layout.
    ApplicationWindow {
        id: channelWindow
        objectName: "channelWindow"
        // Wide enough for every column at its content width (IP included); a narrower window scrolls sideways.
        width: Math.max(980, channelPanel.naturalWidth + 24)
        height: 700
        minimumWidth: 760
        minimumHeight: 320
        visible: false
        title: "Canais e protocolos das UTRs"
        color: Theme.colors.window
        palette: root.palette

        menuBar: MenuBar {
            CopyMenu {
                target: channelPanel
            }
        }

        RowLayout {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            height: 34

            TextField {
                id: channelSearch
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                placeholderText: "Pesquisar"
                Accessible.name: "Pesquisar"
            }
            Button {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                text: "x"
                Accessible.name: "Limpar pesquisa"
                ToolTip.text: "Limpar pesquisa"
                ToolTip.visible: hovered
                ToolTip.delay: 400
                onClicked: channelSearch.clear()
            }
        }

        DataPanel {
            id: channelPanel
            anchors.fill: parent
            anchors.margins: 12
            anchors.topMargin: 54
            title: "Canais e protocolos das UTRs"
            note: "Fonte: base SCADA NMR5 de 2026-07-14 (RANGER_SORTU + RANGER_SOPCP). Tipo do canal como na base: PCI = canal serial, TCP = canal de rede. Baud so em canal serial; IP e porta so em canal TCP."
            headers: ["UTR", "Logic", "Canal", "Canal alternativo", "Endereco no canal", "Protocolo", "Tipo do canal", "Baud", "IP", "Porta"]
            keys: ["utr", "logic", "canal", "canal_alternativo", "endereco", "protocolo", "tipo_canal", "baud", "ip", "porta"]
            // Filters as the user types, in every column; the main window search does not reach this table.
            rows: tables.filteredRows(tables.channelRows, channelSearch.text)
            sizeRows: tables.channelRows
        }
    }

    menuBar: MenuBar {
        Menu {
            title: "NMR5 RTU"
            Action {
                text: "Limpar filtros/calculos"
                onTriggered: resetAll()
            }
        }
        CopyMenu {
            target: root.activePanel
        }
        Menu {
            title: "Tabelas"
            Action {
                text: "Canais e protocolos"
                onTriggered: {
                    channelWindow.show()
                    channelWindow.raise()
                    channelWindow.requestActivate()
                }
            }
        }
        Menu {
            title: "Configuracoes"
            Menu {
                id: themeMenu
                title: "Tema"
                Instantiator {
                    model: Theme.themes
                    delegate: Action {
                        required property var modelData
                        text: modelData.label
                        checkable: true
                        checked: Theme.currentName === modelData.name
                        onTriggered: {
                            root.applyTheme(modelData.name)
                            // A click on the checked item would uncheck it and end the binding.
                            checked = Qt.binding(function() { return Theme.currentName === modelData.name })
                        }
                    }
                    onObjectAdded: function(index, object) { themeMenu.insertAction(index, object) }
                    onObjectRemoved: function(index, object) { themeMenu.removeAction(object) }
                }
            }
        }
        Menu {
            title: "Ajuda"
            Action {
                text: "Sobre"
                onTriggered: aboutDialog.open()
            }
        }
    }

    function calculateAnalog() {
        analogResult = backend.calculateAnalog(limInf, limSup, rangeInf, rangeSup, analogValue, analogMode)
    }

    function resetAll() {
        pointInput = ""
        pointResult = "Resultado"
        limInf = "4"
        limSup = "20"
        rangeInf = "0"
        rangeSup = "10"
        analogMode = backend.analogModeMeasured
        analogValue = "5"
        searchDraft = ""
        tables.clearSearch()
        calculateAnalog()
    }

    // Applies a theme and keeps it for the next run.
    function applyTheme(name) {
        Theme.setTheme(name)
        backend.saveTheme(Theme.currentName)
    }

    function cycleTheme() {
        var names = Theme.themes.map(function(entry) { return entry.name })
        applyTheme(names[(names.indexOf(Theme.currentName) + 1) % names.length])
    }

    // The preset values are measured values, so the input goes back to "Medido" (as in Java and Python).
    function applyPreset(low, high, rLow, rHigh, measured) {
        limInf = low
        limSup = high
        rangeInf = rLow
        rangeSup = rHigh
        analogMode = backend.analogModeMeasured
        analogValue = measured
        calculateAnalog()
    }

    function analogModeIndex() {
        for (var i = 0; i < analogModeOptions.length; i += 1) {
            if (analogModeOptions[i].mode === analogMode) {
                return i
            }
        }
        return 0
    }

    function convertPoint(toBitbyte) {
        var result = toBitbyte ? backend.bitbyteFromPtno(pointInput) : backend.ptnoFromBitbyte(pointInput)
        if (!result.ok) {
            pointResult = result.message
            return
        }
        pointResult = result.display
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.topMargin: 8
        anchors.rightMargin: 12
        anchors.bottomMargin: 8
        spacing: 8

        // The calculator column scrolls when the window is shorter than it (small or scaled screens).
        Flickable {
            id: calcScroll
            objectName: "calcScroll"
            Layout.preferredWidth: 312
            Layout.maximumWidth: 312
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: calcColumn.implicitHeight
            interactive: contentHeight > height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            // Same look as the table scroll bars (DataPanel.qml).
            ScrollBar.vertical: ScrollBar {
                width: 8
                policy: calcScroll.interactive ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                contentItem: Rectangle {
                    implicitWidth: 6
                    radius: 3
                    color: Theme.colors.scrollbar
                }
            }

            ColumnLayout {
                id: calcColumn
                width: calcScroll.width
                spacing: 8

                Text {
                    Layout.preferredWidth: 300
                    Layout.alignment: Qt.AlignHCenter
                    text: "Conversao de Pontos SCADA"
                    color: Theme.colors.text
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                }

                ColumnLayout {
                    Layout.preferredWidth: 300
                    Layout.maximumWidth: 300
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        TextField {
                            id: pointField
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            placeholderText: "Digite PTNO ou BitByte"
                            text: root.pointInput
                            onTextChanged: root.pointInput = text
                        }
                        Button {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            text: "x"
                            onClicked: {
                                pointInput = ""
                                pointResult = "Resultado"
                            }
                        }
                    }

                    TextField {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 28
                        readOnly: true
                        selectByMouse: true
                        text: pointResult
                        color: Theme.colors.mutedText
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                        rightPadding: 12
                        background: Rectangle {
                            color: Theme.colors.readOnlyBg
                            border.color: Theme.colors.readOnlyBorder
                            radius: 4
                        }
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: 16
                        Button {
                            text: "BitByte"
                            Layout.preferredWidth: 96
                            Layout.preferredHeight: 28
                            onClicked: convertPoint(true)
                        }
                        Button {
                            text: "PTNO"
                            Layout.preferredWidth: 96
                            Layout.preferredHeight: 28
                            onClicked: convertPoint(false)
                        }
                    }
                }

                Text {
                    Layout.preferredWidth: 300
                    Layout.alignment: Qt.AlignHCenter
                    text: "Conversao Raw Counts - Bias/Scale"
                    color: Theme.colors.text
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    Layout.topMargin: 12
                }

                ColumnLayout {
                    Layout.preferredWidth: 300
                    Layout.maximumWidth: 300
                    spacing: 8

                    SectionBox {
                        title: "Valores de corrente do transdutor (mA)"
                        implicitHeight: currentForm.implicitHeight + 54
                        ColumnLayout {
                            id: currentForm
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.leftMargin: 12
                            anchors.topMargin: 18
                            width: parent.width - 24
                            spacing: 8
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Lim. inferior" }
                                CalcField { text: limInf; onTextChanged: limInf = text }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Lim. superior" }
                                CalcField { text: limSup; onTextChanged: limSup = text }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Faixas:" }
                                RowLayout {
                                    spacing: 4
                                    Button { text: "0-20 mA"; Layout.preferredWidth: 68; font.pixelSize: 10; onClicked: applyPreset("0", "20", "0", "20", "10") }
                                    Button { text: "4-20 mA"; Layout.preferredWidth: 68; font.pixelSize: 10; onClicked: applyPreset("4", "20", "0", "10", "5") }
                                }
                            }
                        }
                    }

                    SectionBox {
                        title: "Escala do equipamento"
                        implicitHeight: scaleForm.implicitHeight + 54
                        ColumnLayout {
                            id: scaleForm
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.leftMargin: 12
                            anchors.topMargin: 18
                            width: parent.width - 24
                            spacing: 8
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Range inf" }
                                CalcField { text: rangeInf; onTextChanged: rangeInf = text }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Range sup" }
                                CalcField { text: rangeSup; onTextChanged: rangeSup = text }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Entrada" }
                                ComboBox {
                                    Layout.preferredWidth: 132
                                    Layout.preferredHeight: 30
                                    model: analogModeOptions
                                    textRole: "label"
                                    currentIndex: analogModeIndex()
                                    onActivated: analogMode = analogModeOptions[index].mode
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Valor" }
                                CalcField {
                                    text: analogValue
                                    onTextChanged: analogValue = text
                                    onAccepted: calculateAnalog()
                                }
                            }
                            Button {
                                text: "Calcular"
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 84
                                Layout.preferredHeight: 28
                                onClicked: calculateAnalog()
                            }
                        }
                    }

                    SectionBox {
                        id: resultSection
                        title: "Resultado"
                        implicitHeight: resultContent.implicitHeight + 38
                        ColumnLayout {
                            id: resultContent
                            x: 10
                            y: 10
                            width: parent.width - 20
                            spacing: 3
                            ResultRow { label: "Hexa"; value: analogResult.ok ? analogResult.rawHex : "--" }
                            ResultRow { label: "INT16"; value: analogResult.ok && analogResult.rawHex !== "--" ? analogResult.rawInt : "--" }
                            ResultRow { label: "Decimal"; value: analogResult.ok ? analogResult.measuredText : "--" }
                            ResultRow { label: "mA"; value: analogResult.ok ? analogResult.currentText : "--" }
                            ResultRow { label: "BIAS"; value: analogResult.ok ? analogResult.biasText : "--" }
                            ResultRow { label: "SCALE"; value: analogResult.ok ? analogResult.scaleText : "--" }
                            // Two lines, so "FORA ESCALA | ..." and the long error messages are never cut.
                            TextArea {
                                Layout.fillWidth: false
                                Layout.preferredWidth: 226
                                Layout.preferredHeight: 44
                                Layout.topMargin: 5
                                readOnly: true
                                selectByMouse: true
                                wrapMode: TextEdit.Wrap
                                horizontalAlignment: Text.AlignRight
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 8
                                rightPadding: 8
                                topPadding: 4
                                bottomPadding: 4
                                font.pixelSize: 12
                                text: analogResult.ok ? analogResult.status : (analogResult.message || "")
                                color: analogResult.outOfScale ? Theme.colors.warning : Theme.colors.summaryText
                                background: Rectangle { color: Theme.colors.labelBg }
                            }
                        }
                    }
                }

                // Keeps the bottom margin (and so the window height) of the approved layout.
                Item {
                    Layout.fillHeight: true
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            Text {
                text: "Localizacao das UTRs"
                color: Theme.colors.text
                font.pixelSize: 16
                font.bold: true
            }

            RowLayout {
                Layout.fillWidth: true
                TextField {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    placeholderText: "Pesquisar nas tabelas"
                    Accessible.name: "Pesquisar"
                    text: searchDraft
                    // Filters as the user types; Enter and "Ir" still work.
                    onTextChanged: {
                        searchDraft = text
                        tables.searchText = text
                    }
                    onAccepted: tables.searchText = searchDraft
                }
                Button {
                    text: "Ir"
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 34
                    onClicked: tables.searchText = searchDraft
                }
                Button {
                    Layout.preferredWidth: 14
                    Layout.preferredHeight: 14
                    implicitWidth: 14
                    implicitHeight: 14
                    padding: 0
                    topInset: 0
                    bottomInset: 0
                    leftInset: 0
                    rightInset: 0
                    text: ""
                    ToolTip.text: "Tema"
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    background: Rectangle {
                        radius: 7
                        color: Theme.colors.accent
                    }
                    onClicked: cycleTheme()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: tables.searchText.length > 0
                Text {
                    Layout.fillWidth: true
                    text: "Filtro ativo: " + tables.searchText
                    color: Theme.colors.activeText
                    font.pixelSize: 12
                    font.bold: true
                }
                Button {
                    text: "Limpar"
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 24
                    onClicked: {
                        searchDraft = ""
                        tables.clearSearch()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 20
                DataPanel {
                    id: rtuPanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "Localizacao das UTRs"
                    // The two IEC 104 units keep their historic Link values (owner decision 2026-11-13).
                    note: "Obs.: UTR506 e UTR506-1 agora usam o protocolo IEC 60870-5-104 (TCP); os valores de Link mantidos sao os do enlace anterior. As demais UTRs usam IEC 60870-5-101."
                    headers: ["UTR", "SOM", "Logic", "Link", "Localizacao", "Unidade", "Cota [m]", "Eixo"]
                    keys: ["utr", "som", "logic", "link", "localizacao", "unidade", "cota", "eixo"]
                    Layout.preferredWidth: naturalWidth
                    rows: tables.filteredRtuRows
                    sizeRows: tables.rtuRows
                    onActivated: root.activePanel = rtuPanel
                }
                DataPanel {
                    id: cablePanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "Codigo e Cores dos Cabos de UTRs (6006-DC-7199-E R1)"
                    headers: ["Cor", "P&B", "Par", "Fio", "Anilha", "Cor an."]
                    keys: ["cor", "pb", "par", "fio", "anilha", "corAnilha"]
                    Layout.preferredWidth: naturalWidth
                    note: "Grupos Laranja e Violeta: clique na linha (ou Enter/Espaco) abre e fecha os 9 condutores."
                    rows: tables.filteredCableRows
                    sizeRows: tables.cableRows
                    onActivated: root.activePanel = cablePanel
                    groupMarkKey: "par"
                }
            }
        }
    }
}
