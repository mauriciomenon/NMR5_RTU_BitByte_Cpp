import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Chart of the original spreadsheet (Plan1): the line the SCADA uses, eng = BIAS + (SCALE - BIAS) * INT16 / 32767,
// with the five table points and the value of the calculator. Painted with Canvas: no extra Qt module.
ApplicationWindow {
    id: chart
    property var result: ({ ok: false })
    property string transducerLabel: ""
    readonly property var points: result.ok ? result.points : []

    width: 820
    height: 600
    minimumWidth: 640
    minimumHeight: 520
    visible: false
    title: "Grafico da escala"
    color: Theme.colors.window

    onResultChanged: canvas.requestPaint()
    Connections {
        target: Theme
        function onColorsChanged() { canvas.requestPaint() }
    }

    function scadaEng(raw) {
        return result.bias + (result.scale - result.bias) * raw / 32767
    }

    // Count to current as the transducer encodes it: negative counts use 32768 (spreadsheet ROUNDDOWN rule).
    function rawToMa(raw) {
        return raw < 0 ? raw * 20 / 32768 : raw * 20 / 32767
    }

    function fmt(value) {
        return String(Number(value.toPrecision(6)))
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: chart.result.ok
                ? chart.transducerLabel + "  |  Range " + chart.result.rangeInfText + " a " + chart.result.rangeSupText
                  + "  |  BIAS " + chart.result.biasText + "  |  SCALE " + chart.result.scaleText
                : (chart.result.message || "Sem dados.")
            color: chart.result.ok ? Theme.colors.text : Theme.colors.warning
            font.pixelSize: 15
            font.bold: true
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: "SCADA: ENG = BIAS + (SCALE - BIAS) x INT16 / 32767. Linha cheia: faixa do transdutor; "
                + "tracejada: fora dela. Ponto destacado: valor da calculadora."
            color: Theme.colors.mutedText
            font.pixelSize: 12
            wrapMode: Text.Wrap
            HoverHandler { id: formulaHover }
            ToolTip.visible: formulaHover.hovered
            ToolTip.delay: 400
            ToolTip.text: "Unidades de Engenharia"
        }

        Canvas {
            id: canvas
            objectName: "scaleCanvas"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 260
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var c = Theme.colors
                ctx.fillStyle = c.tableBg
                ctx.fillRect(0, 0, width, height)
                var r = chart.result
                if (!r.ok) {
                    return
                }
                var p = chart.points
                var x0 = r.rawMin
                var x1 = 32767
                var values = [chart.scadaEng(x0), chart.scadaEng(x1), chart.scadaEng(r.rawInt)]
                for (var i = 0; i < p.length; i += 1) {
                    values.push(p[i].scada)
                }
                var yLow = Math.min.apply(null, values)
                var yHigh = Math.max.apply(null, values)
                if (yHigh - yLow < 1e-12) {
                    yHigh += 1
                    yLow -= 1
                }
                // Round steps of 1, 2 or 5 times a power of ten.
                var rough = (yHigh - yLow) / 6
                var mag = Math.pow(10, Math.floor(Math.log(rough) / Math.LN10))
                var n = rough / mag
                var step = (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * mag
                var yMin = Math.floor(yLow / step) * step
                var yMax = Math.ceil(yHigh / step) * step

                var left = 96
                var right = 28
                var top = 30
                var bottom = 62
                var w = width - left - right
                var h = height - top - bottom
                function px(raw) { return left + (raw - x0) / (x1 - x0) * w }
                function py(v) { return top + (yMax - v) / (yMax - yMin) * h }
                function line(ax, ay, bx, by) {
                    ctx.beginPath()
                    ctx.moveTo(ax, ay)
                    ctx.lineTo(bx, by)
                    ctx.stroke()
                }
                function dashed(ax, ay, bx, by) {
                    var length = Math.sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay))
                    for (var d = 0; d < length; d += 10) {
                        var e = Math.min(d + 6, length)
                        line(ax + (bx - ax) * d / length, ay + (by - ay) * d / length,
                             ax + (bx - ax) * e / length, ay + (by - ay) * e / length)
                    }
                }

                ctx.font = "12px \"" + Qt.application.font.family + "\""
                ctx.lineWidth = 1
                // Horizontal grid and engineering labels.
                ctx.textAlign = "right"
                ctx.textBaseline = "middle"
                var count = Math.round((yMax - yMin) / step)
                for (var k = 0; k <= count; k += 1) {
                    var v = yMin + k * step
                    ctx.strokeStyle = c.tableBorder
                    line(left, py(v), left + w, py(v))
                    ctx.fillStyle = c.mutedText
                    ctx.fillText(chart.fmt(v), left - 10, py(v))
                }
                // Vertical grid at the INT16 limits and the five points, with INT16 and mA under the axis
                // (the exact mA of each point, as in the table; the limits from the count).
                var ticks = [x0, x1]
                var tickMa = [chart.fmt(chart.rawToMa(x0)), chart.fmt(chart.rawToMa(x1))]
                for (i = 0; i < p.length; i += 1) {
                    var at = ticks.indexOf(p[i].raw)
                    if (at < 0) {
                        ticks.push(p[i].raw)
                        tickMa.push(p[i].maText)
                    } else {
                        tickMa[at] = p[i].maText
                    }
                }
                ctx.textAlign = "center"
                for (i = 0; i < ticks.length; i += 1) {
                    var tx = px(ticks[i])
                    ctx.strokeStyle = c.tableBorder
                    line(tx, top, tx, top + h)
                    ctx.fillStyle = c.text
                    ctx.fillText(String(ticks[i]), tx, top + h + 16)
                    ctx.fillStyle = c.mutedText
                    ctx.fillText(tickMa[i], tx, top + h + 34)
                }
                // Row titles left of the first tick label, which is centered on the axis.
                ctx.textAlign = "right"
                ctx.fillStyle = c.text
                ctx.fillText("INT16", left - 32, top + h + 16)
                ctx.fillStyle = c.mutedText
                ctx.fillText("mA", left - 32, top + h + 34)
                ctx.textAlign = "left"
                ctx.fillStyle = c.text
                ctx.fillText("ENG (SCADA)", left, top - 16)
                // Zero line when the range crosses it.
                if (yMin < 0 && yMax > 0) {
                    ctx.strokeStyle = c.mutedText
                    line(left, py(0), left + w, py(0))
                }

                // SCADA line: dashed over the whole INT16 range, solid inside the transducer range.
                ctx.strokeStyle = c.mutedText
                ctx.lineWidth = 1.5
                dashed(px(x0), py(chart.scadaEng(x0)), px(x1), py(chart.scadaEng(x1)))
                if (p.length > 1) {
                    ctx.strokeStyle = c.accent
                    ctx.lineWidth = 3
                    line(px(p[0].raw), py(p[0].scada), px(p[p.length - 1].raw), py(p[p.length - 1].scada))
                }
                // Five table points with their engineering value.
                ctx.textAlign = "left"
                ctx.textBaseline = "bottom"
                for (i = 0; i < p.length; i += 1) {
                    ctx.fillStyle = c.accent
                    ctx.beginPath()
                    ctx.arc(px(p[i].raw), py(p[i].scada), 5, 0, 2 * Math.PI)
                    ctx.fill()
                    ctx.fillStyle = c.text
                    var labelX = i === p.length - 1 ? px(p[i].raw) - 8 - ctx.measureText(p[i].engText).width : px(p[i].raw) + 8
                    ctx.fillText(p[i].engText, labelX, py(p[i].scada) - 6)
                }
                // Value of the calculator, when its count is inside the chart.
                if (r.rawInt >= x0 && r.rawInt <= x1) {
                    var vx = px(r.rawInt)
                    var vy = py(chart.scadaEng(r.rawInt))
                    ctx.strokeStyle = c.warning
                    ctx.lineWidth = 1
                    dashed(vx, vy, vx, top + h)
                    ctx.fillStyle = c.warning
                    ctx.beginPath()
                    ctx.arc(vx, vy, 6, 0, 2 * Math.PI)
                    ctx.fill()
                    ctx.textBaseline = "top"
                    var valueLabel = r.measuredText + " (" + r.currentText + " mA, " + r.rawInt + ")"
                    var valueX = vx + 10 + ctx.measureText(valueLabel).width > left + w
                        ? vx - 10 - ctx.measureText(valueLabel).width : vx + 10
                    ctx.fillText(valueLabel, valueX, vy + 8)
                }
            }
        }

        // The five points as in Plan1 rows 12-16: UTR side (engineering, mA, INT16, HEXA) and SCADA reading.
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            Repeater {
                model: [{ header: true }].concat(chart.points)
                delegate: Rectangle {
                    id: tableRow
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.preferredHeight: 26
                    color: modelData.header ? Theme.colors.tableHeaderBg : (index % 2 ? Theme.colors.rowOdd : Theme.colors.rowEven)
                    border.color: Theme.colors.tableBorder
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 0
                        Repeater {
                            model: modelData.header
                                ? ["ENG", "Corrente (mA)", "INT16", "HEXA", "SCADA (ENG)"]
                                : [modelData.engText, modelData.maText, String(modelData.raw), modelData.hex, modelData.scadaText]
                            delegate: Text {
                                required property var modelData
                                required property int index
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: modelData
                                color: Theme.colors.text
                                font.bold: tableRow.modelData.header === true
                                // Numbers right, the HEXA code centered (REGRA_VISUAL), header as its column.
                                horizontalAlignment: index === 3 ? Text.AlignHCenter : Text.AlignRight
                                HoverHandler { id: cellHover; enabled: tableRow.modelData.header === true && String(modelData).indexOf("ENG") >= 0 }
                                ToolTip.visible: cellHover.hovered
                                ToolTip.delay: 400
                                ToolTip.text: "Unidades de Engenharia"
                            }
                        }
                    }
                }
            }
        }
    }
}
