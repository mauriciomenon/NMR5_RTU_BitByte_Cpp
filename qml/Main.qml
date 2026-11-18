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
    width: Math.min(fitWidth, Math.max(1170, 332 + 8 + 20 + 24 + rtuPanel.naturalWidth + cablePanel.naturalWidth))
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
    palette.windowText: Theme.colors.text
    palette.button: Theme.colors.buttonBg
    palette.buttonText: Theme.colors.text
    palette.placeholderText: Theme.colors.mutedText
    palette.highlight: Theme.colors.accent

    // BITBYT/PNTNO converter. Texts are the same in the five apps (canonical: Web 0.3.0); the full scope text is
    // in the README.
    property string pointInput: ""
    property string pointLabel: "Resultado"
    property string pointValue: "--"
    property string pointTitle: ""
    property string pointMessage: ""
    readonly property string scopeExceptions: "Excecoes: SEMD1, SEMD3, SEMD4, CAG60, UTRCLP, UTRs pseudo e 4WAY de CD01, ECCANDE e 765kV. Ha pontos divergentes tambem em UTRs padrao (ex.: UTR670-1)."
    // Analog calculator: every field is editable and the others follow the one the user edits; the typed
    // text is never replaced. transducer "0-20", "4-20" or "outro" (typed limits).
    property string transducer: "4-20"
    property string polarity: "unipolar"
    property string limInfText: "4"
    property string limSupText: "20"
    property string rangeInf: "0"
    property string rangeSup: "100"
    property string biasText: ""
    property string scaleText: ""
    property string measuredText: "50"
    property string currentText: ""
    property string rawIntText: ""
    property string rawHexText: ""
    property string valueMode: "measured"
    property var analogResult: ({ ok: false, message: "" })
    property string searchDraft: ""
    // Table of the main window that the menu "Editar" copies from: the last one the user selected in.
    property var activePanel: null

    Component.onCompleted: {
        Theme.setTheme(backend.savedTheme())
        resetAll()
        if (backend.displayWarning.cause) {
            displayWarningDialog.open()
        }
    }

    // Linux, Wayland used as the fallback (REGRA_X11.md): 3 short lines, the command selectable with Copiar, a
    // clickable Ajuda and OK (Enter); Esc closes.
    Dialog {
        id: displayWarningDialog
        objectName: "displayWarningDialog"
        readonly property var warning: backend.displayWarning
        title: warning.title || ""
        modal: true
        width: Math.min(root.width - 40, 640)
        anchors.centerIn: parent
        closePolicy: Popup.CloseOnEscape
        onOpened: warningOk.forceActiveFocus()
        background: Rectangle {
            color: Theme.colors.window
            border.color: Theme.colors.tableBorder
            radius: 8
        }
        header: Label {
            text: displayWarningDialog.title
            color: Theme.colors.text
            font.pixelSize: 16
            font.bold: true
            leftPadding: 18
            topPadding: 14
        }

        contentItem: ColumnLayout {
            spacing: 10
            Label {
                objectName: "warningFirstLine"
                Layout.fillWidth: true
                text: displayWarningDialog.warning.firstLine || ""
                color: Theme.colors.warning
                font.bold: true
                wrapMode: Text.Wrap
            }
            TextEdit {
                objectName: "warningCause"
                Layout.fillWidth: true
                text: displayWarningDialog.warning.cause || ""
                color: Theme.colors.text
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.Wrap
                Accessible.name: text
            }
            RowLayout {
                Layout.fillWidth: true
                visible: !!displayWarningDialog.warning.command
                spacing: 8
                Label {
                    text: (displayWarningDialog.warning.distro || "") + ":"
                    color: Theme.colors.text
                }
                TextField {
                    id: warningCommand
                    objectName: "warningCommand"
                    Layout.fillWidth: true
                    text: displayWarningDialog.warning.command || ""
                    readOnly: true
                    selectByMouse: true
                    Accessible.name: "Comando"
                }
                Button {
                    text: "Copiar"
                    onClicked: tables.copyText(warningCommand.text)
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Label {
                    id: warningHelp
                    objectName: "warningHelp"
                    textFormat: Text.StyledText
                    text: "<a href=\"" + (displayWarningDialog.warning.helpUrl || "") + "\">Ajuda</a>"
                    linkColor: Theme.colors.accent
                    Accessible.name: "Ajuda"
                    onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                    HoverHandler {
                        cursorShape: warningHelp.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
                    }
                }
                Item { Layout.fillWidth: true }
                Button {
                    id: warningOk
                    objectName: "warningOk"
                    text: "OK"
                    highlighted: true
                    Keys.onReturnPressed: displayWarningDialog.accept()
                    Keys.onEnterPressed: displayWarningDialog.accept()
                    onClicked: displayWarningDialog.accept()
                }
            }
        }
    }

    Dialog {
        id: aboutDialog
        objectName: "aboutDialog"
        modal: true
        width: 500
        padding: 0
        standardButtons: Dialog.Ok
        anchors.centerIn: parent
        background: Rectangle {
            color: Theme.colors.window
            border.color: Theme.colors.tableBorder
            radius: 8
        }

        contentItem: ColumnLayout {
            spacing: 0

            // Banner: name, short title form and version, in the theme accent.
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 84
                color: Theme.colors.sectionBg
                radius: 8
                Rectangle {
                    width: 6
                    height: parent.height - 24
                    x: 18
                    anchors.verticalCenter: parent.verticalCenter
                    radius: 3
                    color: Theme.colors.accent
                }
                ColumnLayout {
                    x: 38
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4
                    Text {
                        text: aboutAppName
                        color: Theme.colors.text
                        font.pixelSize: 20
                        font.bold: true
                    }
                    // Same order and wording in the Java, Python and C++ apps.
                    Text {
                        text: "Versao " + aboutAppVersion + " - " + aboutBuild
                        color: Theme.colors.mutedText
                        font.pixelSize: 13
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.margins: 20
                spacing: 12

                Text {
                    Layout.fillWidth: true
                    text: "Conversao BITBYT/PNTNO, calculadora analogica, UTRs e cabos do SCADA NMR5."
                    color: Theme.colors.text
                    font.pixelSize: 13
                    wrapMode: Text.Wrap
                }

                Repeater {
                    // SPDX GPL-2.0-or-later; full text in LICENSE (shipped in every product).
                    model: [["Plataforma", "Qt " + aboutQtVersion + " (QML), " + aboutCppStandard], ["Autor", aboutAuthor], ["Licenca", "GPL v2 ou posterior"]]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 16
                        Text {
                            Layout.preferredWidth: 72
                            text: modelData[0]
                            color: Theme.colors.mutedText
                            font.bold: true
                        }
                        Text {
                            Layout.fillWidth: true
                            text: modelData[1]
                            color: Theme.colors.text
                            wrapMode: Text.Wrap
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: Theme.colors.tableBorder
                }

                // Repository links open in the browser.
                Repeater {
                    model: [["GitHub", aboutRepoUrl], ["GitLab", aboutGitlabUrl]]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 16
                        Text {
                            Layout.preferredWidth: 72
                            text: modelData[0]
                            color: Theme.colors.mutedText
                            font.bold: true
                        }
                        Text {
                            id: linkText
                            Layout.fillWidth: true
                            textFormat: Text.StyledText
                            text: "<a href=\"" + modelData[1] + "\">" + modelData[1].replace("https://", "") + "</a>"
                            linkColor: Theme.colors.accent
                            color: Theme.colors.text
                            wrapMode: Text.WrapAnywhere
                            Accessible.name: modelData[0]
                            onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                            HoverHandler {
                                cursorShape: linkText.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
                            }
                        }
                    }
                }
            }
        }
    }

    ScaleChart {
        id: chartWindow
        objectName: "chartWindow"
        result: root.analogResult
        transducerLabel: (root.transducer === "outro" ? "Limites" : root.transducer + " mA")
            + (root.polarity === "bipolar" ? " bipolar" : " unipolar") + " (" + root.limInfText + " a " + root.limSupText + " mA)"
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
            note: "Fonte: base SCADA NMR5 de 2026-07-14 (RANGER_SORTU + RANGER_SOPCP). PCI = canal serial, TCP = canal de rede."
            headers: ["UTR", "Logic", "Canal", "Canal alternativo", "Endereco no canal", "Protocolo", "Tipo do canal", "Baud", "IP", "Porta"]
            keys: ["utr", "logic", "canal", "canal_alternativo", "endereco", "protocolo", "tipo_canal", "baud", "ip", "porta"]
            // Filters as the user types, in every column; the main window search does not reach this table.
            rows: tables.filteredRows(tables.channelRows, channelSearch.text)
            sizeRows: tables.channelRows
        }
    }

    // Guia NMR5 (Ajuda > Guia NMR5): its own non-modal window, one instance; the main window stays usable.
    // guia.html is a light page with its own colors and fonts, the same in every theme (and in the five apps).
    ApplicationWindow {
        id: guideWindow
        objectName: "guideWindow"
        // Room for the 720 px figures, the side margins and the scroll bar.
        width: 820
        height: Math.min(root.fitHeight, 900)
        minimumWidth: 480
        minimumHeight: 320
        visible: false
        // Own top-level window (not transient for the main one): minimizes and maximizes on its own.
        flags: Qt.Window
        transientParent: null
        title: "Guia NMR5"
        color: "#ffffff"

        Flickable {
            id: guideScroll
            objectName: "guideScroll"
            anchors.fill: parent
            contentWidth: width
            contentHeight: guideText.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {
                width: 10
                policy: ScrollBar.AlwaysOn
            }

            TextEdit {
                id: guideText
                objectName: "guideText"
                width: guideScroll.width - 12
                leftPadding: 24
                rightPadding: 12
                topPadding: 16
                bottomPadding: 24
                readOnly: true
                selectByMouse: true
                textFormat: TextEdit.RichText
                wrapMode: TextEdit.Wrap
                baseUrl: "qrc:/guia/"
                onLinkActivated: function(link) {
                    if (link.startsWith("#")) {
                        root.scrollGuideTo(link.substring(1))
                    } else {
                        Qt.openUrlExternally(link)
                    }
                }
                HoverHandler {
                    cursorShape: guideText.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
                }
            }
        }
    }

    function showGuide() {
        if (guideText.length === 0) {
            guideText.text = backend.guideHtml()
            // A new guide opens at the top (the first layout passes can move the view).
            guideText.cursorPosition = 0
            guideScroll.contentY = 0
            Qt.callLater(function() { guideScroll.contentY = 0 })
        }
        guideWindow.show()
        guideWindow.raise()
        guideWindow.requestActivate()
    }

    // Contents links (#visao ...): TextEdit has no anchor scrolling, so find the section title after the contents
    // list (its second occurrence) and scroll there. Returns false for an unknown anchor.
    function scrollGuideTo(anchor) {
        var match = new RegExp('<a name="' + anchor + '"></a><h[1-6]>(?:<font[^>]*>)?([^<]+)').exec(backend.guideHtml())
        if (!match) {
            return false
        }
        var plain = guideText.getText(0, guideText.length)
        var first = plain.indexOf(match[1])
        var position = plain.indexOf(match[1], first + 1)
        if (position < 0) {
            return false
        }
        var y = guideText.positionToRectangle(position).y - 8
        guideScroll.contentY = Math.max(0, Math.min(y, guideScroll.contentHeight - guideScroll.height))
        return true
    }

    menuBar: MenuBar {
        Menu {
            title: "NMR5 RTU"
            Action {
                text: "Grafico da escala"
                onTriggered: root.showChart()
            }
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
                text: "Guia NMR5"
                onTriggered: root.showGuide()
            }
            Action {
                text: "Sobre"
                onTriggered: aboutDialog.open()
            }
        }
    }

    function valueText(mode) {
        return mode === "measured" ? measuredText : mode === "current_ma" ? currentText
            : mode === "raw_int16" ? rawIntText : rawHexText
    }

    // Same rule as the Web app (updateAnalogForm): the range is the scale, except while BIAS or SCALE is typed,
    // when the range follows them. Only derived fields change: what the user typed keeps its text, and an
    // error changes only the status line.
    function recalc(edited) {
        var r = backend.analogUpdate(transducer, polarity, limInfText, limSupText, rangeInf, rangeSup, biasText,
                                     scaleText, edited || "", valueMode, valueText(valueMode))
        analogResult = r
        if (!r.ok) {
            return
        }
        if (edited === "bias_scale") {
            rangeInf = r.rangeInfText
            rangeSup = r.rangeSupText
        } else {
            biasText = r.biasText
            scaleText = r.scaleText
        }
        if (valueMode !== "measured") measuredText = r.measuredText
        if (valueMode !== "current_ma") currentText = r.currentText
        if (valueMode !== "raw_int16") rawIntText = r.rawIntText
        if (valueMode !== "raw_hex16") rawHexText = r.rawHex
    }

    function editScale(source, field, text) {
        root[field] = text
        recalc(source)
    }

    function editValue(mode, field, text) {
        root[field] = text
        valueMode = mode
        recalc()
    }

    // Typed limits pick the transducer they match ("outro" when none).
    function editLimit(field, text) {
        root[field] = text
        transducer = backend.transducerFor(limInfText, limSupText, polarity)
        recalc()
    }

    // Limits of a named transducer; bipolar is always -20..+20 mA.
    function applyLimits() {
        if (transducer === "outro") return
        limInfText = polarity === "bipolar" ? "-20" : (transducer === "4-20" ? "4" : "0")
        limSupText = "20"
    }

    // Bipolar is the 0-20 mA transducer from -20 to +20 mA: choosing Bipolar forces 0-20 and choosing 4-20
    // goes back to Unipolar.
    function setTransducer(value) {
        transducer = value
        if (value === "4-20") polarity = "unipolar"
        applyLimits()
        recalc()
    }

    function setPolarity(value) {
        polarity = value
        if (value === "bipolar") transducer = "0-20"
        applyLimits()
        recalc()
    }

    function showChart() {
        chartWindow.show()
        chartWindow.raise()
        chartWindow.requestActivate()
    }

    function resetAll() {
        clearPoint()
        transducer = "4-20"
        polarity = "unipolar"
        limInfText = "4"
        limSupText = "20"
        rangeInf = "0"
        rangeSup = "100"
        valueMode = "measured"
        measuredText = "50"
        searchDraft = ""
        tables.clearSearch()
        recalc()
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

    function clearPoint() {
        pointInput = ""
        pointLabel = "Resultado"
        pointValue = "--"
        pointTitle = ""
        pointMessage = ""
    }

    // toBitbyte: the typed number is a BITBYT (IEC address) and the answer is its PNTNO (NM point).
    function convertPoint(toBitbyte) {
        var result = toBitbyte ? backend.bitbyteFromPtno(pointInput) : backend.ptnoFromBitbyte(pointInput)
        pointLabel = result.ok ? (toBitbyte ? "PNTNO do BITBYT " : "BITBYT do PNTNO ") + pointInput.trim() : "Resultado"
        pointValue = result.ok ? String(result.value) : "--"
        pointTitle = result.title
        pointMessage = result.message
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
            Layout.preferredWidth: 332
            Layout.maximumWidth: 332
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
                    Layout.preferredWidth: 320
                    Layout.alignment: Qt.AlignHCenter
                    text: "Conversao de Pontos SCADA"
                    color: Theme.colors.text
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                }

                ColumnLayout {
                    Layout.preferredWidth: 320
                    Layout.maximumWidth: 320
                    spacing: 8

                    // One visible line; the exceptions are only in the tooltip of the "?" (full text in the README).
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            id: scopeNote
                            objectName: "pointScopeNote"
                            Layout.fillWidth: true
                            Layout.maximumWidth: 294
                            text: "Regra do SDRM Secao 21. Para um ponto especifico, o banco e a referencia."
                            color: Theme.colors.mutedText
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            id: scopeHint
                            objectName: "scopeHint"
                            // A click (or UI Automation Invoke) keeps the tooltip open; hover and focus show it too.
                            property bool pinned: false
                            // One line of the note text high (about 1 em), never a big icon next to it.
                            readonly property int side: Math.max(14, Math.ceil(scopeMetrics.height))
                            FontMetrics {
                                id: scopeMetrics
                                font: scopeNote.font
                            }
                            Layout.preferredWidth: side
                            Layout.preferredHeight: side
                            Layout.alignment: Qt.AlignVCenter
                            padding: 0
                            text: "?"
                            Accessible.name: "Excecoes"
                            Accessible.description: root.scopeExceptions
                            onClicked: pinned = !pinned
                            onHoveredChanged: if (!hovered) pinned = false
                            background: Rectangle {
                                radius: scopeHint.side / 2
                                color: scopeHint.down || scopeHint.pinned ? Theme.colors.activeBg : Theme.colors.buttonBg
                                border.color: scopeHint.visualFocus ? Theme.colors.accent : Theme.colors.inputBorder
                            }
                            contentItem: Text {
                                text: scopeHint.text
                                color: scopeHint.down || scopeHint.pinned ? Theme.colors.activeText : Theme.colors.text
                                font.family: scopeNote.font.family
                                font.pixelSize: Math.round(scopeHint.side * 0.75)
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            ToolTip {
                                id: scopeTip
                                objectName: "scopeTip"
                                visible: scopeHint.hovered || scopeHint.visualFocus || scopeHint.pinned
                                delay: scopeHint.pinned ? 0 : 400
                                // Wrapped at a column width instead of one screen-wide line; to the right of the
                                // "?", over the tables, so the converter stays visible.
                                width: 300
                                x: scopeHint.width + 8
                                y: -4
                                text: root.scopeExceptions
                                contentItem: Text {
                                    text: scopeTip.text
                                    color: Theme.colors.text
                                    wrapMode: Text.WordWrap
                                }
                                background: Rectangle {
                                    color: Theme.colors.sectionBg
                                    border.color: Theme.colors.inputBorder
                                    radius: 4
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: "BITBYT (endereco IEC) ou PNTNO (ponto NM)"
                        color: Theme.colors.text
                    }
                    TextField {
                        id: pointField
                        objectName: "pointField"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        Accessible.name: "BITBYT (endereco IEC) ou PNTNO (ponto NM)"
                        text: root.pointInput
                        onTextChanged: root.pointInput = text
                        onAccepted: root.convertPoint(true)
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Button {
                            objectName: "toBitbyteButton"
                            text: "BITBYT → PNTNO"
                            Layout.preferredWidth: 116
                            Layout.preferredHeight: 28
                            onClicked: root.convertPoint(true)
                            ToolTip.text: "Numero digitado = BITBYT (endereco IEC). Atalho: Enter"
                            ToolTip.visible: hovered
                            ToolTip.delay: 400
                        }
                        Button {
                            objectName: "toPtnoButton"
                            text: "PNTNO → BITBYT"
                            Layout.preferredWidth: 116
                            Layout.preferredHeight: 28
                            onClicked: root.convertPoint(false)
                            ToolTip.text: "Numero digitado = PNTNO (ponto NM)"
                            ToolTip.visible: hovered
                            ToolTip.delay: 400
                        }
                        Button {
                            objectName: "pointClear"
                            text: "Limpar"
                            Layout.fillWidth: true
                            Layout.preferredHeight: 28
                            onClicked: root.clearPoint()
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        FieldLabel {
                            objectName: "pointLabel"
                            Layout.preferredWidth: 170
                            text: root.pointLabel
                        }
                        ResultValue {
                            objectName: "pointResult"
                            Accessible.name: "Resultado"
                            text: root.pointValue
                        }
                    }

                    // "<title>: <message>" in the note style; errors and warnings in the warning color.
                    Label {
                        objectName: "pointMessage"
                        Layout.fillWidth: true
                        Layout.maximumWidth: 320
                        visible: root.pointMessage.length > 0
                        textFormat: Text.StyledText
                        text: "<b>" + root.pointTitle + ":</b> " + root.pointMessage
                        Accessible.name: root.pointTitle + ": " + root.pointMessage
                        color: root.pointTitle === "Resultado" ? Theme.colors.text : Theme.colors.warning
                        wrapMode: Text.WordWrap
                    }
                }

                Text {
                    Layout.preferredWidth: 320
                    Layout.alignment: Qt.AlignHCenter
                    text: "Conversao Raw Counts - Bias/Scale"
                    color: Theme.colors.text
                    font.pixelSize: 16
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    Layout.topMargin: 12
                }

                ColumnLayout {
                    Layout.preferredWidth: 320
                    Layout.maximumWidth: 320
                    spacing: 8

                    SectionBox {
                        title: "Transdutor"
                        implicitHeight: transducerForm.implicitHeight + 54
                        ColumnLayout {
                            id: transducerForm
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.leftMargin: 12
                            anchors.topMargin: 18
                            width: parent.width - 24
                            spacing: 8
                            // Radio buttons show the state without a popup (and UI Automation reaches them).
                            // "Outro" is the state of typed limits that match no transducer.
                            Repeater {
                                model: [
                                    { label: "Tipo (mA)", key: "transducer", options: [["0-20", "0-20", "0-20 mA"], ["4-20", "4-20", "4-20 mA"], ["outro", "Outro", "Outro"]] },
                                    { label: "Faixa", key: "polarity", options: [["unipolar", "Unipolar", "Unipolar"], ["bipolar", "Bipolar", "Bipolar"]] },
                                ]
                                delegate: RowLayout {
                                    id: choiceRow
                                    required property var modelData
                                    spacing: 10
                                    FieldLabel { text: choiceRow.modelData.label }
                                    Repeater {
                                        model: choiceRow.modelData.options
                                        delegate: RadioButton {
                                            required property var modelData
                                            Layout.preferredHeight: 30
                                            text: modelData[1]
                                            Accessible.name: modelData[2]
                                            spacing: 4
                                            checked: root[choiceRow.modelData.key] === modelData[0]
                                            onClicked: choiceRow.modelData.key === "transducer"
                                                ? root.setTransducer(modelData[0]) : root.setPolarity(modelData[0])
                                        }
                                    }
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Lim. inferior" }
                                CalcField {
                                    objectName: "fieldLimInf"
                                    Accessible.name: "Lim. inferior"
                                    text: root.limInfText
                                    onTextChanged: if (text !== root.limInfText) root.editLimit("limInfText", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Lim. superior" }
                                CalcField {
                                    objectName: "fieldLimSup"
                                    Accessible.name: "Lim. superior"
                                    text: root.limSupText
                                    onTextChanged: if (text !== root.limSupText) root.editLimit("limSupText", text)
                                }
                            }
                            ResultRow {
                                label: "Faixa INT16"
                                value: root.polarity === "bipolar" ? "-32768 a 32767" : "0 a 32767"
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
                            // Range or BIAS/SCALE: the pair edited last defines the scale, the other follows.
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Range inf" }
                                CalcField {
                                    objectName: "fieldRangeInf"
                                    Accessible.name: "Range inf"
                                    text: root.rangeInf
                                    onTextChanged: if (text !== root.rangeInf) root.editScale("range", "rangeInf", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Range sup" }
                                CalcField {
                                    objectName: "fieldRangeSup"
                                    Accessible.name: "Range sup"
                                    text: root.rangeSup
                                    onTextChanged: if (text !== root.rangeSup) root.editScale("range", "rangeSup", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "BIAS" }
                                CalcField {
                                    objectName: "fieldBias"
                                    Accessible.name: "BIAS"
                                    text: root.biasText
                                    onTextChanged: if (text !== root.biasText) root.editScale("bias_scale", "biasText", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "SCALE" }
                                CalcField {
                                    objectName: "fieldScale"
                                    Accessible.name: "SCALE"
                                    text: root.scaleText
                                    onTextChanged: if (text !== root.scaleText) root.editScale("bias_scale", "scaleText", text)
                                }
                            }
                        }
                    }

                    SectionBox {
                        id: resultSection
                        title: "Valor (UTR → SCADA)"
                        implicitHeight: resultContent.implicitHeight + 54
                        ColumnLayout {
                            id: resultContent
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.leftMargin: 12
                            anchors.topMargin: 18
                            width: parent.width - 24
                            spacing: 8
                            // Any of the four fields can be typed; the other three follow it.
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "Medido" }
                                CalcField {
                                    objectName: "fieldMeasured"
                                    Accessible.name: "Medido"
                                    text: root.measuredText
                                    onTextChanged: if (text !== root.measuredText) root.editValue("measured", "measuredText", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "mA" }
                                CalcField {
                                    objectName: "fieldCurrent"
                                    Accessible.name: "mA"
                                    text: root.currentText
                                    onTextChanged: if (text !== root.currentText) root.editValue("current_ma", "currentText", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "INT16" }
                                CalcField {
                                    objectName: "fieldInt16"
                                    Accessible.name: "INT16"
                                    text: root.rawIntText
                                    onTextChanged: if (text !== root.rawIntText) root.editValue("raw_int16", "rawIntText", text)
                                }
                            }
                            RowLayout {
                                spacing: 10
                                FieldLabel { text: "HEX16" }
                                CalcField {
                                    objectName: "fieldHex16"
                                    Accessible.name: "HEX16"
                                    text: root.rawHexText
                                    onTextChanged: if (text !== root.rawHexText) root.editValue("raw_hex16", "rawHexText", text)
                                }
                            }
                            // Two lines, so "FORA ESCALA | ..." and the long error messages are never cut.
                            TextArea {
                                objectName: "analogStatus"
                                Accessible.name: "Status"
                                Layout.fillWidth: false
                                Layout.preferredWidth: 244
                                Layout.preferredHeight: 44
                                Layout.topMargin: 2
                                readOnly: true
                                selectByMouse: true
                                wrapMode: TextEdit.Wrap
                                horizontalAlignment: Text.AlignRight
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 8
                                rightPadding: 8
                                topPadding: 4
                                bottomPadding: 4
                                text: analogResult.ok ? analogResult.status : (analogResult.message || "")
                                color: analogResult.outOfScale ? Theme.colors.warning : Theme.colors.summaryText
                                background: Rectangle { color: Theme.colors.labelBg }
                            }
                            Button {
                                text: "Grafico"
                                Accessible.name: "Grafico"
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 96
                                Layout.preferredHeight: 28
                                onClicked: root.showChart()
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
                    objectName: "themeButton"
                    Accessible.name: "Tema"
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
                    note: "Obs.: UTR506 e UTR506-1 utilizam o protocolo IEC 60870-5-104 (TCP); os valores de Link mantidos sao os do enlace anterior."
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
                    rows: tables.filteredCableRows
                    sizeRows: tables.cableRows
                    onActivated: root.activePanel = cablePanel
                    groupMarkKey: "par"
                }
            }
        }
    }
}
