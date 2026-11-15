import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1170
    height: 900
    minimumWidth: 980
    minimumHeight: 820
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
    readonly property var themeOrder: ["gruvbox", "dark", "light", "gray", "blue", "dracula"]

    Component.onCompleted: resetAll()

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
            implicitHeight: 330
            radius: 6

            ColumnLayout {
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
                Text {
                    Layout.fillWidth: true
                    text: "Versao " + aboutAppVersion
                    color: Theme.colors.text
                }
                Text {
                    Layout.fillWidth: true
                    text: "Conversao BitByte/PTNO, calculo analogico (Raw Counts BIAS/SCALE) e localizacao de UTRs e cabos do SCADA NMR5 (Itaipu)."
                    color: Theme.colors.text
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: "Linguagem: " + aboutCppStandard + ", Qt " + aboutQtVersion + " (QML)"
                    color: Theme.colors.text
                    wrapMode: Text.Wrap
                }
                Text {
                    Layout.fillWidth: true
                    text: "Build: " + aboutBuildTools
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
        width: 980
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

        TextField {
            id: channelSearch
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            height: 34
            placeholderText: "Pesquisar"
            Accessible.name: "Pesquisar"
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
            widths: [72, 44, 46, 96, 104, 112, 82, 52, 96, 48]
            // Filters as the user types, in every column; the main window search does not reach this table.
            rows: tables.filteredRows(tables.channelRows, channelSearch.text)
        }
    }

    menuBar: MenuBar {
        Menu {
            title: "NMR5 RTU"
            Action {
                text: "Escuro"
                checkable: true
                checked: Theme.currentName === "dark"
                onTriggered: Theme.setTheme("dark")
            }
            Action {
                text: "Claro"
                checkable: true
                checked: Theme.currentName === "light"
                onTriggered: Theme.setTheme("light")
            }
            Action {
                text: "Cinza"
                checkable: true
                checked: Theme.currentName === "gray"
                onTriggered: Theme.setTheme("gray")
            }
            Action {
                text: "Azul"
                checkable: true
                checked: Theme.currentName === "blue"
                onTriggered: Theme.setTheme("blue")
            }
            Action {
                text: "Gruvbox"
                checkable: true
                checked: Theme.currentName === "gruvbox"
                onTriggered: Theme.setTheme("gruvbox")
            }
            Action {
                text: "Dracula"
                checkable: true
                checked: Theme.currentName === "dracula"
                onTriggered: Theme.setTheme("dracula")
            }
            MenuSeparator {}
            Action {
                text: "Limpar filtros/calculos"
                onTriggered: resetAll()
            }
            MenuSeparator {}
            Action {
                text: "Sobre"
                onTriggered: aboutDialog.open()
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

    function cycleTheme() {
        var currentIndex = themeOrder.indexOf(Theme.currentName)
        var nextIndex = currentIndex < 0 ? 0 : (currentIndex + 1) % themeOrder.length
        Theme.setTheme(themeOrder[nextIndex])
    }

    function applyPreset(low, high, rLow, rHigh, measured) {
        limInf = low
        limSup = high
        rangeInf = rLow
        rangeSup = rHigh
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

        ColumnLayout {
            Layout.preferredWidth: 312
            Layout.maximumWidth: 312
            Layout.fillHeight: true
            Layout.alignment: Qt.AlignTop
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
                            CalcField { text: limInf; onTextEdited: limInf = text }
                        }
                        RowLayout {
                            spacing: 10
                            FieldLabel { text: "Lim. superior" }
                            CalcField { text: limSup; onTextEdited: limSup = text }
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
                            CalcField { text: rangeInf; onTextEdited: rangeInf = text }
                        }
                        RowLayout {
                            spacing: 10
                            FieldLabel { text: "Range sup" }
                            CalcField { text: rangeSup; onTextEdited: rangeSup = text }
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
                                onTextEdited: analogValue = text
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
                        ResultRow { label: "Decimal"; value: analogResult.ok ? analogResult.measured : "--" }
                        ResultRow { label: "mA"; value: analogResult.ok ? analogResult.current : "--" }
                        ResultRow { label: "BIAS"; value: analogResult.ok ? analogResult.bias : "--" }
                        ResultRow { label: "SCALE"; value: analogResult.ok ? analogResult.scale : "--" }
                        TextField {
                            Layout.fillWidth: false
                            Layout.preferredWidth: 226
                            Layout.preferredHeight: 30
                            Layout.topMargin: 5
                            readOnly: true
                            selectByMouse: true
                            horizontalAlignment: Text.AlignRight
                            leftPadding: 8
                            rightPadding: 8
                            font.pixelSize: 12
                            text: analogResult.ok
                                ? Number(analogResult.current).toPrecision(4)
                                    + " mA | " + Number(analogResult.rangePercent).toFixed(1)
                                    + "% range | " + Number(analogResult.rawPercent).toFixed(1)
                                    + "% raw"
                                : (analogResult.message || "")
                            color: analogResult.outOfScale ? Theme.colors.warning : Theme.colors.summaryText
                            background: Rectangle { color: Theme.colors.labelBg }
                        }
                    }
                }
            }

            Item {
                Layout.fillHeight: true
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
                    onTextChanged: searchDraft = text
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
                    Layout.preferredWidth: 3
                    title: "Localizacao das UTRs"
                    // The two IEC 104 units keep their historic Link values (owner decision 2026-11-13).
                    note: "Obs.: UTR506 e UTR506-1 agora usam o protocolo IEC 60870-5-104 (TCP); os valores de Link mantidos sao os do enlace anterior. As demais UTRs usam IEC 60870-5-101."
                    headers: ["UTR", "SOM", "Logic", "Link", "Localizacao", "Unidade", "Cota [m]", "Eixo"]
                    keys: ["utr", "som", "logic", "link", "localizacao", "unidade", "cota", "eixo"]
                    widths: [84, 74, 40, 38, 126, 58, 54, 42]
                    rows: tables.filteredRtuRows
                    onActivated: root.activePanel = rtuPanel
                }
                DataPanel {
                    id: cablePanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 2
                    title: "Codigo e Cores dos Cabos de UTRs (6006-DC-7199-E R1)"
                    headers: ["Cor", "P&B", "Par", "Fio", "Anilha", "Cor an."]
                    keys: ["cor", "pb", "par", "fio", "anilha", "corAnilha"]
                    // Par is wide enough for the group mark plus a range ("> 37-40").
                    widths: [68, 56, 56, 38, 44, 60]
                    rows: tables.filteredCableRows
                    onActivated: root.activePanel = cablePanel
                    groupMarkKey: "par"
                }
            }
        }
    }
}
