#include "AnalogCalculator.h"
#include "AppBackend.h"
#include "DisplayMode.h"
#include "PointCalculator.h"
#include "TableData.h"
#include "TableProvider.h"

#include <QtTest/QtTest>

#include <QCryptographicHash>
#include <QFile>
#include <QSet>
#include <QTemporaryDir>

#include <cmath>
#include <limits>

namespace {

void expectNear(double actual, double expected, double epsilon)
{
    QVERIFY2(std::abs(actual - expected) <= epsilon, qPrintable(QStringLiteral("expected %1, got %2")
        .arg(expected, 0, 'f', 6)
        .arg(actual, 0, 'f', 6)));
}

const QString pseudoNote = QStringLiteral(
    "Faixa de pseudo ponto: BITBYT 0 nas UTRs padrao. SEMD1, SEMD3 e SEMD4 tem pontos reais aqui.");
// TEXTOS_sostat.md section 3: the five title + message pairs of the converter (same in the five apps).
const QString invalidMessage = QStringLiteral("Entrada invalida ou fora das faixas do SDRM.");
const QString analogNote = QStringLiteral("Faixa 0-2047: mesmo numero (analogico, SOANLG).");
const QString twoWayNote = QStringLiteral("Bloco 2WAY sem timestamp (Secao 21). Se for analogico (SOANLG): BITBYT = PNTNO.");

} // namespace

class CalculatorTests final : public QObject {
    Q_OBJECT

private slots:
    void analogMeasuredInput();
    void analogCurrentInput();
    void analogRawInput();
    void analogInvalidRanges();
    void backendAnalogModeIds();
    void analogRawBoundaries();
    void backendAcceptsDotDecimalInput();
    void backendAcceptsCommaDecimalInput();
    void backendRawInputAcceptsNegativeValues();
    void backendRejectsHexAboveFfff();
    void backendHugeRawInputIsFlagged();
    void pointBoundaryCases();
    void pointSostat();
    void pointDigital();
    void pointBlock();
    void pointPseudoAndInvalidText();
    void tableDataLoadsCsvRows();
    void tableDataFallbackComplete();
    void tableProviderClearsSearch();
    void backendRejectsNegativeHex();
    void backendInt16Range();
    void backendRejectsNonFinite();
    void analogRawRoundTrip();
    void analogFullScaleNotOutOfScale();
    void pointInputEdgeCases();
    void pointReverseBoundaries();
    void pointGapValues();
    void pointRoundTrip();
    void sostatVectors();
    void sostatNoRegression();
    void licenseIsGpl2OrLater();
    void cableTableMatchesSourceDocument();
    void analogEdgeParityWithPython();
    void inputGrammar();
    void channelTable();
    void compiledTablesMatchCsv();
    void cableGroupsExpand();
    void searchCoversEveryColumn();
    void copiedRowsText();
    void analogDisplayText();
    void searchIgnoresAccents();
    void analogScadaBiasScale_data();
    void analogScadaBiasScale();
    void analogScadaRoundTrip_data();
    void analogScadaRoundTrip();
    void analogSpreadsheetTable();
    void analogScaleIsRangeSup();
    void analogBipolarEncoding();
    void updateLimitsPerTransducer();
    void updateInverseBiasScale_data();
    void updateInverseBiasScale();
    void updateInverseErrors();
    void updateEveryValueField();
    void updatePointsUnipolar();
    void updatePointsBipolar();
    void displayModeDecision();
    void tableColumnAlignment();
};

void CalculatorTests::analogMeasuredInput()
{
    const AnalogResult result = AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 5.0, AnalogInputMode::Measured);
    QVERIFY(result.ok);
    expectNear(result.measured, 5.0, 0.0001);
    expectNear(result.current, 12.0, 0.0001);
    expectNear(result.bias, -2.5, 0.0001);
    expectNear(result.scale, 10.0, 0.0001);
    QCOMPARE(result.rawInt, 19660);
    expectNear(result.rangePercent, 50.0, 0.0001);
    QVERIFY(!result.outOfScale);
}

void CalculatorTests::analogCurrentInput()
{
    const AnalogResult result = AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 12.0, AnalogInputMode::CurrentMa);
    QVERIFY(result.ok);
    expectNear(result.measured, 5.0, 0.0001);
    expectNear(result.current, 12.0, 0.0001);
    QCOMPARE(result.rawInt, 19660);
}

void CalculatorTests::analogRawInput()
{
    const AnalogResult result = AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 16383.0, AnalogInputMode::RawInt16);
    QVERIFY(result.ok);
    expectNear(result.current, 9.9998, 0.001);
    expectNear(result.measured, 3.7499, 0.001);
    QCOMPARE(result.rawInt, 16383);
}

void CalculatorTests::analogInvalidRanges()
{
    const AnalogResult rangeResult = AnalogCalculator::calculate(4.0, 20.0, 10.0, 10.0, 5.0, AnalogInputMode::Measured);
    QVERIFY(!rangeResult.ok);
    QCOMPARE(rangeResult.error, QStringLiteral("Range superior deve ser diferente do inferior"));

    const AnalogResult zeroLimSupResult = AnalogCalculator::calculate(4.0, 0.0, 0.0, 10.0, 5.0, AnalogInputMode::Measured);
    QVERIFY(!zeroLimSupResult.ok);
    QCOMPARE(zeroLimSupResult.error, QStringLiteral("Limite superior deve ser diferente de zero"));

    const AnalogResult currentResult = AnalogCalculator::calculate(4.0, 4.0, 0.0, 10.0, 5.0, AnalogInputMode::Measured);
    QVERIFY(!currentResult.ok);
    QCOMPARE(currentResult.error, QStringLiteral("Limites de corrente invalidos"));
}

void CalculatorTests::backendAnalogModeIds()
{
    const AppBackend backend;
    const QVariantList modeOptions = backend.analogModeOptions();
    QCOMPARE(modeOptions.size(), 4);
    QCOMPARE(modeOptions.first().toMap().value(QStringLiteral("mode")).toString(), backend.analogModeMeasured());

    const QVariantMap measured = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("5"),
        QStringLiteral("measured"));
    QVERIFY(measured.value(QStringLiteral("ok")).toBool());
    QCOMPARE(measured.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x4ccc"));

    const QVariantMap current = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("12"),
        QStringLiteral("current_ma"));
    QVERIFY(current.value(QStringLiteral("ok")).toBool());
    QCOMPARE(current.value(QStringLiteral("rawInt")).toInt(), 19660);

    const QVariantMap invalid = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("5"),
        QStringLiteral("Medido"));
    QVERIFY(!invalid.value(QStringLiteral("ok")).toBool());
    QCOMPARE(invalid.value(QStringLiteral("message")).toString(), QStringLiteral("Modo analogico invalido."));
}

void CalculatorTests::analogRawBoundaries()
{
    const AnalogResult low = AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 0.0, AnalogInputMode::RawInt16);
    QVERIFY(low.ok);
    expectNear(low.current, 0.0, 0.0001);
    expectNear(low.measured, -2.5, 0.0001);
    QCOMPARE(low.rawInt, 0);
    expectNear(low.rawPercent, 0.0, 0.0001);
    QVERIFY(low.outOfScale);

    const AnalogResult high = AnalogCalculator::calculate(
        4.0, 20.0, 0.0, 10.0, AnalogCalculator::RawMax, AnalogInputMode::RawInt16);
    QVERIFY(high.ok);
    expectNear(high.measured, 10.0, 0.0001);
    expectNear(high.current, 20.0, 0.0001);
    QCOMPARE(high.rawInt, AnalogCalculator::RawMax);
    expectNear(high.rawPercent, 100.0, 0.0001);
    QVERIFY(!high.outOfScale);

    const AnalogResult out = AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 20.0, AnalogInputMode::Measured);
    QVERIFY(out.ok);
    QVERIFY(out.outOfScale);
}

void CalculatorTests::backendAcceptsDotDecimalInput()
{
    const AppBackend backend;
    const QVariantMap result = backend.calculateAnalog(
        QStringLiteral("4.0"),
        QStringLiteral("20.0"),
        QStringLiteral("0.0"),
        QStringLiteral("10.0"),
        QStringLiteral("5.5"),
        QStringLiteral("measured"));

    QVERIFY(result.value(QStringLiteral("ok")).toBool());
    QCOMPARE(result.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x51ea"));
}

void CalculatorTests::backendAcceptsCommaDecimalInput()
{
    const AppBackend backend;
    const QVariantMap result = backend.calculateAnalog(
        QStringLiteral("4,0"),
        QStringLiteral("20,0"),
        QStringLiteral("0,0"),
        QStringLiteral("10,0"),
        QStringLiteral("5,5"),
        backend.analogModeMeasured());

    QVERIFY(result.value(QStringLiteral("ok")).toBool());
    QCOMPARE(result.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x51ea"));
}

void CalculatorTests::backendRawInputAcceptsNegativeValues()
{
    const AppBackend backend;
    const QVariantMap negativeHex = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("0xe667"),
        QStringLiteral("raw_hex16"));
    QVERIFY(negativeHex.value(QStringLiteral("ok")).toBool());
    QCOMPARE(negativeHex.value(QStringLiteral("rawInt")).toInt(), -6553);
    QCOMPARE(negativeHex.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0xe667"));
    QVERIFY(negativeHex.value(QStringLiteral("outOfScale")).toBool());

    const QVariantMap negativeInt = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("-6553"),
        QStringLiteral("raw_int16"));
    QVERIFY(negativeInt.value(QStringLiteral("ok")).toBool());
    QCOMPARE(negativeInt.value(QStringLiteral("rawInt")).toInt(), -6553);
    QCOMPARE(negativeInt.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0xe667"));
    QVERIFY(negativeInt.value(QStringLiteral("outOfScale")).toBool());

    const QVariantMap aboveRange = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QString::number(AnalogCalculator::RawMax + 1),
        QStringLiteral("raw_int16"));
    QVERIFY(!aboveRange.value(QStringLiteral("ok")).toBool());

    const AnalogResult negativeMeasured = AnalogCalculator::calculate(
        4.0, 20.0, 0.0, 10.0, -5.0, AnalogInputMode::Measured);
    QVERIFY(negativeMeasured.ok);
    QCOMPARE(negativeMeasured.rawInt, -6553);
    QVERIFY(negativeMeasured.outOfScale);
}

void CalculatorTests::backendRejectsHexAboveFfff()
{
    const AppBackend backend;
    const QVariantMap highHex = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("0x10000"),
        QStringLiteral("raw_hex16"));
    QVERIFY(!highHex.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        highHex.value(QStringLiteral("message")).toString(),
        QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff."));

    const QVariantMap badInt = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("abc"),
        QStringLiteral("raw_int16"));
    QVERIFY(!badInt.value(QStringLiteral("ok")).toBool());
    QCOMPARE(badInt.value(QStringLiteral("message")).toString(), QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767."));
}

void CalculatorTests::pointBoundaryCases()
{
    const PointResult sostatMax = PointCalculator::bitbyteFromPtno(QStringLiteral("2047"));
    QVERIFY(sostatMax.ok);
    QCOMPARE(sostatMax.value, 2047);
    const PointResult sostatOutOfRange = PointCalculator::ptnoFromBitbyte(QStringLiteral("10240"));
    QVERIFY(!sostatOutOfRange.ok);

    const PointResult digitalMax = PointCalculator::bitbyteFromPtno(QStringLiteral("11023"));
    QVERIFY(digitalMax.ok);
    QCOMPARE(digitalMax.value, 2046);
    const PointResult digitalMaxReverse = PointCalculator::ptnoFromBitbyte(QStringLiteral("2046"));
    QVERIFY(digitalMaxReverse.ok);
    QCOMPARE(digitalMaxReverse.value, 11023);

    const PointResult digitalAnalogMin = PointCalculator::bitbyteFromPtno(QStringLiteral("15000"));
    QVERIFY(digitalAnalogMin.ok);
    QCOMPARE(digitalAnalogMin.value, 2048);
    const PointResult digitalAnalogMax = PointCalculator::bitbyteFromPtno(QStringLiteral("16023"));
    QVERIFY(digitalAnalogMax.ok);
    QCOMPARE(digitalAnalogMax.value, 4094);
    const PointResult digitalAnalogOdd = PointCalculator::ptnoFromBitbyte(QStringLiteral("2049"));
    QVERIFY(!digitalAnalogOdd.ok);

    const PointResult block2Max = PointCalculator::bitbyteFromPtno(QStringLiteral("36063"));
    QVERIFY(block2Max.ok);
    QCOMPARE(block2Max.value, 5751);
    const PointResult block2Reverse = PointCalculator::ptnoFromBitbyte(QStringLiteral("5751"));
    QVERIFY(block2Reverse.ok);
    QCOMPARE(block2Reverse.value, 36063);

    const PointResult block3Min = PointCalculator::bitbyteFromPtno(QStringLiteral("36088"));
    QVERIFY(block3Min.ok);
    QCOMPARE(block3Min.value, 5808);
    const PointResult block3Max = PointCalculator::bitbyteFromPtno(QStringLiteral("36095"));
    QVERIFY(block3Max.ok);
    QCOMPARE(block3Max.value, 5815);

    const PointResult pseudoForwardInvalid = PointCalculator::bitbyteFromPtno(QStringLiteral("51192"));
    QVERIFY(!pseudoForwardInvalid.ok);
    const PointResult pseudoMaxReverse = PointCalculator::ptnoFromBitbyte(QStringLiteral("8192"));
    QVERIFY(pseudoMaxReverse.ok);
    QCOMPARE(pseudoMaxReverse.value, 0);
}

void CalculatorTests::pointSostat()
{
    const PointResult bitbyte = PointCalculator::bitbyteFromPtno(QStringLiteral("0"));
    QVERIFY(bitbyte.ok);
    QCOMPARE(bitbyte.value, 0);
    QCOMPARE(bitbyte.message, analogNote);

    const PointResult identity = PointCalculator::bitbyteFromPtno(QStringLiteral("100"));
    QVERIFY(identity.ok);
    QCOMPARE(identity.value, 100);

    const PointResult sostatReverseInvalid = PointCalculator::ptnoFromBitbyte(QStringLiteral("8193"));
    QVERIFY(!sostatReverseInvalid.ok);
}

void CalculatorTests::pointDigital()
{
    const PointResult bitbyte = PointCalculator::bitbyteFromPtno(QStringLiteral("10000"));
    QVERIFY(bitbyte.ok);
    QCOMPARE(bitbyte.value, 0);
    QCOMPARE(bitbyte.message, QString());

    const PointResult ptno = PointCalculator::ptnoFromBitbyte(QStringLiteral("0"));
    QVERIFY(ptno.ok);
    QCOMPARE(ptno.value, 10000);
    QCOMPARE(ptno.message, twoWayNote);

    const PointResult invalid = PointCalculator::ptnoFromBitbyte(QStringLiteral("1"));
    QVERIFY(!invalid.ok);
    QCOMPARE(invalid.message, invalidMessage);
}

void CalculatorTests::pointBlock()
{
    const PointResult first = PointCalculator::bitbyteFromPtno(QStringLiteral("25000"));
    QVERIFY(first.ok);
    QCOMPARE(first.value, 4608);

    const PointResult lastInByte = PointCalculator::bitbyteFromPtno(QStringLiteral("25007"));
    QVERIFY(lastInByte.ok);
    QCOMPARE(lastInByte.value, 4615);

    const PointResult nextBlock = PointCalculator::bitbyteFromPtno(QStringLiteral("25008"));
    QVERIFY(nextBlock.ok);
    QCOMPARE(nextBlock.value, 4624);

    const PointResult ptno = PointCalculator::ptnoFromBitbyte(QStringLiteral("4615"));
    QVERIFY(ptno.ok);
    QCOMPARE(ptno.value, 25007);

    const PointResult invalid = PointCalculator::ptnoFromBitbyte(QStringLiteral("4616"));
    QVERIFY(!invalid.ok);
    QCOMPARE(invalid.message, invalidMessage);
}

void CalculatorTests::pointPseudoAndInvalidText()
{
    const PointResult pseudoForwardInvalid = PointCalculator::bitbyteFromPtno(QStringLiteral("50000"));
    QVERIFY(!pseudoForwardInvalid.ok);

    const PointResult ptno = PointCalculator::ptnoFromBitbyte(QStringLiteral("7000"));
    QVERIFY(ptno.ok);
    QCOMPARE(ptno.value, 0);
    QCOMPARE(ptno.message, pseudoNote);

    const PointResult invalid = PointCalculator::bitbyteFromPtno(QStringLiteral("abc"));
    QVERIFY(!invalid.ok);
    QCOMPARE(invalid.message, invalidMessage);
}

void CalculatorTests::tableDataLoadsCsvRows()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString rtuPath = tempDir.filePath(QStringLiteral("rtu_rows.csv"));
    QFile rtuFile(rtuPath);
    QVERIFY(rtuFile.open(QIODevice::WriteOnly | QIODevice::Text));
    rtuFile.write("utr,som,logic,link,localizacao,unidade,cota,eixo\n");
    rtuFile.write("UTR999,Z99R01,99,88,Teste,U99,123,A-B\n");
    rtuFile.close();

    QString error;
    const QVariantList rows = TableData::rtuRowsFromCsv(rtuPath, &error);
    QCOMPARE(error, QString());
    QCOMPARE(rows.size(), 1);
    const QVariantMap row = rows.first().toMap();
    QCOMPARE(row.value(QStringLiteral("utr")).toString(), QStringLiteral("UTR999"));
    QCOMPARE(row.value(QStringLiteral("text")).toString(), QStringLiteral("utr999 z99r01 99 88 teste u99 123 a-b"));

    const QString badPath = tempDir.filePath(QStringLiteral("bad.csv"));
    QFile badFile(badPath);
    QVERIFY(badFile.open(QIODevice::WriteOnly | QIODevice::Text));
    badFile.write("wrong,header\n");
    badFile.close();

    const QVariantList invalidRows = TableData::rtuRowsFromCsv(badPath, &error);
    QVERIFY(invalidRows.isEmpty());
    QCOMPARE(error, QStringLiteral("Cabecalho CSV invalido"));

    error.clear();
    const QVariantList missingRows = TableData::cableRowsFromCsv(tempDir.filePath(QStringLiteral("missing.csv")), &error);
    QVERIFY(missingRows.isEmpty());
    QVERIFY(!error.isEmpty());

    const QString shortPath = tempDir.filePath(QStringLiteral("short.csv"));
    QFile shortFile(shortPath);
    QVERIFY(shortFile.open(QIODevice::WriteOnly | QIODevice::Text));
    shortFile.write("cor,pb,par,fio,anilha,corAnilha\n");
    shortFile.write("Azul,Preto,1,11,I\n");
    shortFile.close();

    error.clear();
    const QVariantList shortRows = TableData::cableRowsFromCsv(shortPath, &error);
    QVERIFY(shortRows.isEmpty());
    QCOMPARE(error, QStringLiteral("Linha CSV invalida: 2"));
}

void CalculatorTests::backendHugeRawInputIsFlagged()
{
    const AppBackend backend;
    const QVariantMap hugeMeasured = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("1000000"),
        QStringLiteral("measured"));
    QVERIFY(hugeMeasured.value(QStringLiteral("ok")).toBool());
    QVERIFY(hugeMeasured.value(QStringLiteral("outOfScale")).toBool());
    QCOMPARE(hugeMeasured.value(QStringLiteral("rawInt")).toInt(), std::numeric_limits<int>::max());
    // Outside int16 there is no meaningful hex (was a masked "0xffff" before 2026-11-13).
    QCOMPARE(hugeMeasured.value(QStringLiteral("rawHex")).toString(), QStringLiteral("--"));

    const QVariantMap hugeInt = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("3000000000"),
        QStringLiteral("raw_int16"));
    QVERIFY(!hugeInt.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        hugeInt.value(QStringLiteral("message")).toString(),
        QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767."));

    const QVariantMap hugeHex = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("0xffffffff"),
        QStringLiteral("raw_hex16"));
    QVERIFY(!hugeHex.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        hugeHex.value(QStringLiteral("message")).toString(),
        QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff."));

    const QVariantMap notANumber = backend.calculateAnalog(
        QStringLiteral("4"),
        QStringLiteral("20"),
        QStringLiteral("0"),
        QStringLiteral("10"),
        QStringLiteral("nan"),
        QStringLiteral("measured"));
    QVERIFY(!notANumber.value(QStringLiteral("ok")).toBool());
}

void CalculatorTests::tableDataFallbackComplete()
{
    const QVariantList rtuRows = TableData::rtuRows();
    QCOMPARE(rtuRows.size(), 66);
    const QVariantMap lastRtu = rtuRows.last().toMap();
    QCOMPARE(lastRtu.value(QStringLiteral("utr")).toString(), QStringLiteral("SEMD3"));
    QCOMPARE(lastRtu.value(QStringLiteral("logic")).toString(), QStringLiteral("105"));
    QCOMPARE(lastRtu.value(QStringLiteral("link")).toString(), QStringLiteral("72"));
    QCOMPARE(lastRtu.value(QStringLiteral("som")).toString(), QStringLiteral("-"));
    const QVariantMap semd1 = rtuRows.at(64).toMap();
    QCOMPARE(semd1.value(QStringLiteral("utr")).toString(), QStringLiteral("SEMD1"));
    QCOMPARE(semd1.value(QStringLiteral("logic")).toString(), QStringLiteral("102"));
    QCOMPARE(semd1.value(QStringLiteral("link")).toString(), QStringLiteral("68"));

    const QVariantList cableRows = TableData::cableRows();
    QCOMPARE(cableRows.size(), 42);
    const QVariantMap lastCable = cableRows.last().toMap();
    QCOMPARE(lastCable.value(QStringLiteral("par")).toString(), QStringLiteral("37-40"));
}

// Cases where the C++ and Python versions disagreed in the 2026-11-13 differential test.
void CalculatorTests::analogEdgeParityWithPython()
{
    AppBackend backend;
    // Raw 35388 is outside int16: no masked hex that looks like a valid reading.
    const QVariantMap outside = backend.calculateAnalog(
        QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"),
        QStringLiteral("11"), QStringLiteral("measured"));
    QVERIFY(outside.value(QStringLiteral("ok")).toBool());
    QCOMPARE(outside.value(QStringLiteral("rawHex")).toString(), QStringLiteral("--"));
    QVERIFY(outside.value(QStringLiteral("outOfScale")).toBool());

    // Last in-range values keep their hex.
    const QVariantMap top = backend.calculateAnalog(
        QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"),
        QStringLiteral("32767"), QStringLiteral("raw_int16"));
    QCOMPARE(top.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x7fff"));
    const QVariantMap bottom = backend.calculateAnalog(
        QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"),
        QStringLiteral("-32768"), QStringLiteral("raw_int16"));
    QCOMPARE(bottom.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x8000"));

    // A range that overflows double is an error, not inf in the result.
    const QString huge = QLatin1Char('1') + QString(308, QLatin1Char('0')); // 1e308: the fields take no exponent
    const QVariantMap overflow = backend.calculateAnalog(
        QStringLiteral("4"), QStringLiteral("20"), QLatin1Char('-') + huge, huge,
        QStringLiteral("5"), QStringLiteral("measured"));
    QVERIFY(!overflow.value(QStringLiteral("ok")).toBool());
}

// Grouped rows of the cable color table, as printed in Itaipu doc 6006-DC-7199-E R1 (docs/).
void CalculatorTests::cableTableMatchesSourceDocument()
{
    const QStringList expected{
        QStringLiteral("17-20|51-59|I|Laranja"),
        QStringLiteral("21-24|61-69|II|Laranja"),
        QStringLiteral("25-28|71-79|III|Laranja"),
        QStringLiteral("29-32|81-89|IV|Laranja"),
        QStringLiteral("33-36|91-99|I|Violeta"),
        QStringLiteral("37-40|01-09|II|Violeta"),
    };
    QStringList actual;
    for (const QVariant& value : TableData::cableRows()) {
        const QVariantMap row = value.toMap();
        const QString ring = row.value(QStringLiteral("corAnilha")).toString();
        if (ring == QStringLiteral("Laranja") || ring == QStringLiteral("Violeta")) {
            actual << QStringList{row.value(QStringLiteral("par")).toString(), row.value(QStringLiteral("fio")).toString(),
                                  row.value(QStringLiteral("anilha")).toString(), ring}
                          .join(QLatin1Char('|'));
        }
    }
    QCOMPARE(actual, expected);
}

void CalculatorTests::tableProviderClearsSearch()
{
    TableProvider provider;
    provider.setSearchText(QStringLiteral("UTR612"));
    QCOMPARE(provider.searchText(), QStringLiteral("utr612"));
    QCOMPARE(provider.filteredRtuRows().size(), 2);

    provider.clearSearch();
    QVERIFY(provider.searchText().isEmpty());
    QCOMPARE(provider.filteredRtuRows().size(), provider.rtuRows().size());
}

namespace {

QVariantMap analogDefault(const QString& value, const QString& mode)
{
    return AppBackend().calculateAnalog(
        QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"), value, mode);
}

} // namespace

void CalculatorTests::backendRejectsNegativeHex()
{
    const QString rangeMessage = QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff.");
    for (const char* text : {"-1", "-0x1", "-ffffffff", "-8000"}) {
        const QVariantMap result = analogDefault(QString::fromLatin1(text), QStringLiteral("raw_hex16"));
        QVERIFY2(!result.value(QStringLiteral("ok")).toBool(), text);
        QCOMPARE(result.value(QStringLiteral("message")).toString(), rangeMessage);
    }

    const QVariantMap zero = analogDefault(QStringLiteral("0x0000"), QStringLiteral("raw_hex16"));
    QVERIFY(zero.value(QStringLiteral("ok")).toBool());
    QCOMPARE(zero.value(QStringLiteral("rawInt")).toInt(), 0);

    const QVariantMap lowest = analogDefault(QStringLiteral("8000"), QStringLiteral("raw_hex16"));
    QVERIFY(lowest.value(QStringLiteral("ok")).toBool());
    QCOMPARE(lowest.value(QStringLiteral("rawInt")).toInt(), -32768);

    const QVariantMap highest = analogDefault(QStringLiteral(" 0xFFFF "), QStringLiteral("raw_hex16"));
    QVERIFY(highest.value(QStringLiteral("ok")).toBool());
    QCOMPARE(highest.value(QStringLiteral("rawInt")).toInt(), -1);
    QCOMPARE(highest.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0xffff"));
}

void CalculatorTests::backendInt16Range()
{
    const QString rangeMessage = QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767.");
    for (const char* text : {"32768", "-32769", "65535", "-3000000000"}) {
        const QVariantMap result = analogDefault(QString::fromLatin1(text), QStringLiteral("raw_int16"));
        QVERIFY2(!result.value(QStringLiteral("ok")).toBool(), text);
        QCOMPARE(result.value(QStringLiteral("message")).toString(), rangeMessage);
    }

    const QVariantMap lowest = analogDefault(QStringLiteral("-32768"), QStringLiteral("raw_int16"));
    QVERIFY(lowest.value(QStringLiteral("ok")).toBool());
    QCOMPARE(lowest.value(QStringLiteral("rawInt")).toInt(), -32768);
    QCOMPARE(lowest.value(QStringLiteral("rawHex")).toString(), QStringLiteral("0x8000"));

    const QVariantMap highest = analogDefault(QStringLiteral("32767"), QStringLiteral("raw_int16"));
    QVERIFY(highest.value(QStringLiteral("ok")).toBool());
    QCOMPARE(highest.value(QStringLiteral("rawInt")).toInt(), 32767);
    QVERIFY(!highest.value(QStringLiteral("outOfScale")).toBool());

    // The calculator itself must not cast an out-of-range or fractional raw.
    QVERIFY(!AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 32768.0, AnalogInputMode::RawInt16).ok);
    QVERIFY(!AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 1.5, AnalogInputMode::RawHex16).ok);
    QVERIFY(!AnalogCalculator::calculate(
        4.0, 20.0, 0.0, 10.0, std::numeric_limits<double>::quiet_NaN(), AnalogInputMode::RawInt16).ok);
}

void CalculatorTests::backendRejectsNonFinite()
{
    const AppBackend backend;
    const QStringList messages{
        QStringLiteral("Limite inferior: valor numerico invalido."),
        QStringLiteral("Limite superior: valor numerico invalido."),
        QStringLiteral("Range inf: valor numerico invalido."),
        QStringLiteral("Range sup: valor numerico invalido."),
        QStringLiteral("Valor: valor numerico invalido."),
    };
    for (const char* text : {"inf", "-inf", "+inf", "nan", "INF", "NaN"}) {
        for (qsizetype field = 0; field < messages.size(); ++field) {
            QStringList args{
                QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"), QStringLiteral("5")};
            args[field] = QString::fromLatin1(text);
            const QVariantMap result = backend.calculateAnalog(
                args.at(0), args.at(1), args.at(2), args.at(3), args.at(4), QStringLiteral("measured"));
            QVERIFY2(!result.value(QStringLiteral("ok")).toBool(), text);
            QCOMPARE(result.value(QStringLiteral("message")).toString(), messages.at(field));
        }
    }

    const QVariantMap current = analogDefault(QStringLiteral("inf"), QStringLiteral("current_ma"));
    QVERIFY(!current.value(QStringLiteral("ok")).toBool());
    QCOMPARE(current.value(QStringLiteral("message")).toString(), QStringLiteral("Valor: valor numerico invalido."));
}

void CalculatorTests::analogRawRoundTrip()
{
    struct Limits {
        double limInf;
        double limSup;
    };
    for (const Limits& limits : {Limits{4.0, 20.0}, Limits{1.0, 5.0}, Limits{0.0, 7.3}}) {
        for (int raw = AnalogCalculator::RawMin; raw <= AnalogCalculator::RawMax; ++raw) {
            for (const AnalogInputMode mode : {AnalogInputMode::RawInt16, AnalogInputMode::RawHex16}) {
                const AnalogResult result = AnalogCalculator::calculate(
                    limits.limInf, limits.limSup, 0.0, 10.0, raw, mode);
                if (!result.ok || result.rawInt != raw) {
                    QFAIL(qPrintable(QStringLiteral("limSup %1 raw %2 -> ok %3 rawInt %4")
                        .arg(limits.limSup).arg(raw).arg(result.ok).arg(result.rawInt)));
                }
                // Unipolar keeps the original formulas (32767 on both sides); the 32768 rule is bipolar only.
                const double current = (raw * limits.limSup) / AnalogCalculator::RawMax;
                if (result.current != current
                    || result.rawPercent != (static_cast<double>(raw) / AnalogCalculator::RawMax) * 100.0) {
                    QFAIL(qPrintable(QStringLiteral("limSup %1 raw %2 changed current or rawPercent")
                        .arg(limits.limSup).arg(raw)));
                }
            }
        }
    }
}

void CalculatorTests::analogFullScaleNotOutOfScale()
{
    // (3.3 - -0.3) * 20 / 3.6 evaluates to 20.000000000000004 in doubles.
    const AnalogResult rounded = AnalogCalculator::calculate(0.0, 20.0, -0.3, 3.3, 3.3, AnalogInputMode::Measured);
    QVERIFY(rounded.ok);
    QCOMPARE(rounded.rawInt, AnalogCalculator::RawMax);
    QVERIFY(!rounded.outOfScale);

    for (const double limInf : {0.0, 1.0, 4.0}) {
        for (const double limSup : {5.0, 10.0, 20.0}) {
            for (const double rangeInf : {0.0, 0.1, -0.3, 1.1, -50.0}) {
                for (const double rangeSup : {0.3, 0.7, 1.3, 3.3, 10.1, 99.9, 150.0}) {
                    for (const double measured : {rangeInf, rangeSup}) {
                        const AnalogResult result = AnalogCalculator::calculate(
                            limInf, limSup, rangeInf, rangeSup, measured, AnalogInputMode::Measured);
                        if (!result.ok || result.outOfScale) {
                            QFAIL(qPrintable(QStringLiteral("lim %1..%2 range %3..%4 measured %5 flagged")
                                .arg(limInf).arg(limSup).arg(rangeInf).arg(rangeSup).arg(measured)));
                        }
                    }
                }
            }
            for (const double current : {limInf, limSup}) {
                QVERIFY(!AnalogCalculator::calculate(
                    limInf, limSup, 0.0, 10.0, current, AnalogInputMode::CurrentMa).outOfScale);
            }
        }
    }

    // The tolerance must not hide real excursions.
    QVERIFY(AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 20.001, AnalogInputMode::CurrentMa).outOfScale);
    QVERIFY(AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 3.999, AnalogInputMode::CurrentMa).outOfScale);
    QVERIFY(AnalogCalculator::calculate(4.0, 20.0, 0.0, 10.0, 10.001, AnalogInputMode::Measured).outOfScale);
}

void CalculatorTests::pointInputEdgeCases()
{
    const QString invalid = invalidMessage;
    for (const char* text : {"-1", "", "   ", "99999999999", "10.0", "1e3", "0x10", "12 34"}) {
        const PointResult forward = PointCalculator::bitbyteFromPtno(QString::fromLatin1(text));
        QVERIFY2(!forward.ok, text);
        QCOMPARE(forward.message, invalid);
        QCOMPARE(forward.value, -1);
        const PointResult reverse = PointCalculator::ptnoFromBitbyte(QString::fromLatin1(text));
        QVERIFY2(!reverse.ok, text);
        QCOMPARE(reverse.message, invalid);
        QCOMPARE(reverse.value, -1);
    }

    const PointResult padded = PointCalculator::bitbyteFromPtno(QStringLiteral(" 100 "));
    QVERIFY(padded.ok);
    QCOMPARE(padded.value, 100);
    QCOMPARE(padded.message, analogNote);
    const PointResult paddedReverse = PointCalculator::ptnoFromBitbyte(QStringLiteral(" 100 "));
    QVERIFY(paddedReverse.ok);
    QCOMPARE(paddedReverse.value, 10050);

    const PointResult plus = PointCalculator::bitbyteFromPtno(QStringLiteral("+5"));
    QVERIFY(plus.ok);
    QCOMPARE(plus.value, 5);
    const PointResult plusReverse = PointCalculator::ptnoFromBitbyte(QStringLiteral("+5"));
    QVERIFY(!plusReverse.ok);
    QCOMPARE(plusReverse.message, invalidMessage);
}

void CalculatorTests::pointReverseBoundaries()
{
    struct Case {
        int bitbyte;
        int ptno;
    };
    for (const Case& item : {
            Case{2048, 15000}, Case{4094, 16023}, Case{4608, 25000}, Case{4727, 25063},
            Case{5632, 36000}, Case{5808, 36088}, Case{5815, 36095}, Case{7000, 0}}) {
        const PointResult result = PointCalculator::ptnoFromBitbyte(QString::number(item.bitbyte));
        QVERIFY2(result.ok, qPrintable(QString::number(item.bitbyte)));
        QCOMPARE(result.value, item.ptno);
    }

    const PointResult odd = PointCalculator::ptnoFromBitbyte(QStringLiteral("4095"));
    QVERIFY(!odd.ok);
    QCOMPARE(odd.message, invalidMessage);
}

void CalculatorTests::pointGapValues()
{
    const QString outOfRange = invalidMessage;
    for (const int ptno : {2048, 9999, 11024, 14999, 16024, 19999, 20256, 24999, 25256, 32999, 33256, 35999, 36256, 65535}) {
        const PointResult result = PointCalculator::bitbyteFromPtno(QString::number(ptno));
        QVERIFY2(!result.ok, qPrintable(QString::number(ptno)));
        QCOMPARE(result.message, outOfRange);
    }
    for (const int bitbyte : {
            2047, 4104, 4607, 4616, 4623, 4728, 5631, 5640, 5752, 5807, 5816, 6136, 6144, 6999, 8193, 65535}) {
        const PointResult result = PointCalculator::ptnoFromBitbyte(QString::number(bitbyte));
        QVERIFY2(!result.ok, qPrintable(QString::number(bitbyte)));
        QCOMPARE(result.message, outOfRange);
    }
}

void CalculatorTests::pointRoundTrip()
{
    struct Range {
        int first;
        int last;
    };
    for (const Range& range : {
            Range{10000, 11023}, Range{15000, 16023}, Range{20000, 20255}, Range{25000, 25255},
            Range{33000, 33255}, Range{36000, 36255}}) {
        int previous = -1;
        for (int ptno = range.first; ptno <= range.last; ++ptno) {
            const PointResult forward = PointCalculator::bitbyteFromPtno(QString::number(ptno));
            QVERIFY2(forward.ok, qPrintable(QString::number(ptno)));
            QVERIFY2(forward.value > previous, qPrintable(QString::number(ptno)));
            previous = forward.value;
            const PointResult reverse = PointCalculator::ptnoFromBitbyte(QString::number(forward.value));
            QVERIFY2(reverse.ok, qPrintable(QString::number(ptno)));
            QCOMPARE(reverse.value, ptno);
        }
    }
}

namespace {

constexpr int E = -1; // error expected

struct SostatVector {
    int input;
    int expected;
};

// AUDITORIA_SOSTAT.md 6.2: BITBYT (IEC address) -> PNTNO (NM point).
constexpr SostatVector kForwardVectors[] = {
    {10000, 0}, {10001, 2}, {10590, 1180}, {11023, 2046}, {11024, E},
    {15000, 2048}, {15134, 2316}, {16023, 4094}, {16024, E},
    {20000, 4096}, {20007, 4103}, {20008, 4112}, {20064, 4224}, {20255, 4599}, {20256, E},
    {25000, 4608}, {25007, 4615}, {25008, 4624}, {25063, 4727}, {25064, 4736}, {25133, 4869}, {25143, 4887},
    {25255, 5111}, {25256, E},
    {33000, 5120}, {33008, 5136}, {33255, 5623}, {33256, E},
    {36000, 5632}, {36023, 5671}, {36063, 5751}, {36064, 5760}, {36086, 5798}, {36087, 5799}, {36088, 5808},
    {36094, 5814}, {36095, 5815}, {36255, 6135}, {36256, E},
    {0, 0}, {1, 1}, {156, 156}, {2047, 2047},
    {2048, E}, {9999, E}, {40000, E}, {66817, E},
};

// AUDITORIA_SOSTAT.md 6.3: PNTNO -> BITBYT.
constexpr SostatVector kReverseVectors[] = {
    {0, 10000}, {2, 10001}, {1180, 10590}, {2046, 11023}, {1, E}, {2047, E}, {2049, E}, {4095, E},
    {2048, 15000}, {2316, 15134}, {4094, 16023},
    {4096, 20000}, {4103, 20007}, {4104, E}, {4112, 20008}, {4599, 20255}, {4600, E},
    {4608, 25000}, {4615, 25007}, {4616, E}, {4624, 25008}, {4727, 25063}, {4728, E}, {4736, 25064},
    {4869, 25133}, {4887, 25143}, {5111, 25255}, {5112, E},
    {5120, 33000}, {5127, 33007}, {5128, E}, {5136, 33008}, {5623, 33255},
    {5632, 36000}, {5671, 36023}, {5751, 36063}, {5752, E}, {5760, 36064}, {5798, 36086}, {5799, 36087},
    {5808, 36088}, {5814, 36094}, {5815, 36095}, {5816, E}, {6135, 36255}, {6136, E},
    {6144, E}, {6999, E}, {7000, 0}, {7934, 0}, {8192, 0}, {8193, E},
};

// The rule up to 1.4.0, kept only to prove that no answer that was a number changed.
int oldBitbyteFromPtno(int x)
{
    if (x >= 0 && x <= 2047) return x;
    if (x >= 10000 && x <= 11023) return (x - 10000) * 2;
    if (x >= 15000 && x <= 16023) return (x - 15000) * 2 + 2048;
    if (x >= 25000 && x <= 25063) return ((x - 25000) / 8) * 16 + (x - 25000) % 8 + 4608;
    if (x >= 36000 && x <= 36063) return ((x - 36000) / 8) * 16 + (x - 36000) % 8 + 5632;
    if (x >= 36088 && x <= 36095) return ((x - 36088) / 8) * 16 + (x - 36088) % 8 + 5808;
    return E;
}

int oldPtnoFromBitbyte(int n)
{
    if (n >= 0 && n <= 2047) return n % 2 == 0 ? n / 2 + 10000 : E;
    if (n >= 2048 && n <= 4095) return n % 2 == 0 ? (n - 2048) / 2 + 15000 : E;
    if (n >= 4608 && n <= 4727) return (n - 4608) % 16 > 7 ? E : n + 20392 - 8 * ((n - 4608) / 16);
    if (n >= 5632 && n <= 5751) return (n - 5632) % 16 > 7 ? E : n + 30368 - 8 * ((n - 5632) / 16);
    if (n >= 5808 && n <= 5815) return 36088 + (n - 5808);
    if (n >= 7000 && n <= 8192) return 0;
    return E;
}

} // namespace

// Every vector of the specification shared by the five apps (Web, Python, Java, C++, Rust).
void CalculatorTests::sostatVectors()
{
    const auto check = [](const PointResult& result, int input, int expected, const QString& title,
                           const QString& message) {
        const QByteArray label = QByteArray::number(input);
        QVERIFY2(result.ok == (expected != E), label.constData());
        QVERIFY2(result.value == expected, label.constData());
        QVERIFY2(result.title == title, label.constData());
        QVERIFY2(result.message == message, label.constData());
    };
    for (const SostatVector& item : kForwardVectors) {
        const PointResult result = PointCalculator::bitbyteFromPtno(QString::number(item.input));
        if (item.expected == E) {
            check(result, item.input, E, QStringLiteral("Erro"), invalidMessage);
        } else {
            check(result, item.input, item.expected, QStringLiteral("Resultado"), item.input <= 2047 ? analogNote : QString());
        }
    }
    for (const SostatVector& item : kReverseVectors) {
        const PointResult result = PointCalculator::ptnoFromBitbyte(QString::number(item.input));
        if (item.expected == E) {
            check(result, item.input, E, QStringLiteral("Erro"), invalidMessage);
        } else if (item.input >= 7000) {
            check(result, item.input, item.expected, QStringLiteral("Aviso"), pseudoNote);
        } else {
            check(result, item.input, item.expected, QStringLiteral("Resultado"), item.input <= 2047 ? twoWayNote : QString());
        }
    }
    for (const char* text : {"-1", "abc", ""}) {
        for (const PointResult& result : {PointCalculator::bitbyteFromPtno(QString::fromLatin1(text)),
                 PointCalculator::ptnoFromBitbyte(QString::fromLatin1(text))}) {
            QVERIFY2(!result.ok, text);
            QCOMPARE(result.title, QStringLiteral("Erro"));
            QCOMPARE(result.message, invalidMessage);
        }
    }

    // What QML receives.
    const AppBackend backend;
    const QVariantMap answer = backend.bitbyteFromPtno(QStringLiteral("36086"));
    QVERIFY(answer.value(QStringLiteral("ok")).toBool());
    QCOMPARE(answer.value(QStringLiteral("value")).toInt(), 5798);
    QCOMPARE(answer.value(QStringLiteral("title")).toString(), QStringLiteral("Resultado"));
    QCOMPARE(answer.value(QStringLiteral("message")).toString(), QString());
    const QVariantMap pseudo = backend.ptnoFromBitbyte(QStringLiteral("7000"));
    QCOMPARE(pseudo.value(QStringLiteral("title")).toString(), QStringLiteral("Aviso"));
    QCOMPARE(pseudo.value(QStringLiteral("message")).toString(), pseudoNote);
    const QVariantMap error = backend.ptnoFromBitbyte(QStringLiteral("4104"));
    QVERIFY(!error.value(QStringLiteral("ok")).toBool());
    QCOMPARE(error.value(QStringLiteral("title")).toString(), QStringLiteral("Erro"));
    QCOMPARE(error.value(QStringLiteral("message")).toString(), invalidMessage);

    // The 3072 valid BITBYT of 10000-36255 come back unchanged, without a repeated PNTNO.
    QSet<int> pntno;
    for (int x = 10000; x <= 36255; ++x) {
        const PointResult forward = PointCalculator::bitbyteFromPtno(QString::number(x));
        if (forward.ok) {
            QVERIFY2(!pntno.contains(forward.value), qPrintable(QString::number(x)));
            pntno.insert(forward.value);
            QCOMPARE(PointCalculator::ptnoFromBitbyte(QString::number(forward.value)).value, x);
        }
    }
    QCOMPARE(pntno.size(), 3072);

    // From -5 to 9000 in both directions only the five title + message pairs of the specification appear.
    QSet<QString> pairs;
    for (int x = -5; x <= 9000; ++x) {
        for (const PointResult& result : {PointCalculator::bitbyteFromPtno(QString::number(x)),
                 PointCalculator::ptnoFromBitbyte(QString::number(x))}) {
            pairs.insert(result.title + QStringLiteral("|") + result.message);
        }
    }
    const QSet<QString> expected{
        QStringLiteral("Erro|") + invalidMessage,
        QStringLiteral("Resultado|") + analogNote,
        QStringLiteral("Resultado|") + twoWayNote,
        QStringLiteral("Aviso|") + pseudoNote,
        QStringLiteral("Resultado|"),
    };
    QCOMPARE(pairs, expected);
}

// LICENSE is the GPL v2 text of every NMR5 repo, byte for byte; the About line and the products say the same.
void CalculatorTests::licenseIsGpl2OrLater()
{
    QFile license(QStringLiteral(NMR5_SOURCE_DIR "/LICENSE"));
    QVERIFY(license.open(QIODevice::ReadOnly));
    const QByteArray text = license.readAll();
    QCOMPARE(QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex(),
        QByteArray("189b1af95d661151e054cea10c91b3d754e4de4d3fecfb074c1fb29476f7167b"));
    QVERIFY(text.simplified().startsWith("GNU GENERAL PUBLIC LICENSE Version 2"));
    const auto read = [](const char* path) {
        QFile file(QStringLiteral(NMR5_SOURCE_DIR "/") + QLatin1String(path));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    };
    QVERIFY(read("qml/Main.qml").contains(QStringLiteral("[\"Licenca\", \"GPL v2 ou posterior\"]")));
    QVERIFY(read("tools/linux/copyright").startsWith(QStringLiteral("Licenca: GPL-2.0-or-later.")));
    QVERIFY(read("CMakeLists.txt").contains(QStringLiteral("install(FILES LICENSE ")));
    QVERIFY(read("scripts/bundle_debian.sh").contains(QStringLiteral("$root_dir/LICENSE")));
    QVERIFY(read("tools/installer/nmr5_rtu.nsi").contains(QStringLiteral("Delete \"$INSTDIR\\LICENSE\"")));
    QVERIFY(!read("README.md").contains(QStringLiteral("Copyright")));
}

// -5..70000 in both directions: every input that gave a number up to 1.4.0 gives the same number; the only
// change is 888 inputs per direction that were an error and now convert.
void CalculatorTests::sostatNoRegression()
{
    int newForward = 0;
    int newReverse = 0;
    for (int x = -5; x <= 70000; ++x) {
        const QString text = QString::number(x);
        const PointResult forward = PointCalculator::bitbyteFromPtno(text);
        const PointResult reverse = PointCalculator::ptnoFromBitbyte(text);
        QVERIFY2(forward.ok == (forward.value != E) && reverse.ok == (reverse.value != E), qPrintable(text));
        if (x < 0) {
            QVERIFY2(!forward.ok && !reverse.ok, qPrintable(text));
            continue;
        }
        if (oldBitbyteFromPtno(x) != E) {
            QVERIFY2(forward.value == oldBitbyteFromPtno(x), qPrintable(text));
        } else if (forward.ok) {
            ++newForward;
        }
        if (oldPtnoFromBitbyte(x) != E) {
            QVERIFY2(reverse.value == oldPtnoFromBitbyte(x), qPrintable(text));
        } else if (reverse.ok) {
            ++newReverse;
        }
    }
    QCOMPARE(newForward, 888);
    QCOMPARE(newReverse, 888);
}

// Input grammar shared by the three apps (same table in the Java and Python repos): Unicode whitespace is
// trimmed, then only an optional sign and ASCII digits are a number.
void CalculatorTests::inputGrammar()
{
    struct Case {
        const char16_t* text;
        bool ok;
        int value;
    };
    const Case cases[] = {
        {u" 7 ", true, 7},
        {u"\t+5\u00a0", true, 5},
        {u"-0", true, 0},
        {u"\u3000 9 \u3000", true, 9},
        {u"\u20078\u202f\u001f", true, 8},
        {u"\uff11\uff12", false, 0}, // fullwidth 12
        {u"\u0663", false, 0}, // Arabic-Indic 3
        {u"\u0969", false, 0}, // Devanagari 3
        {u"1 2", false, 0},
        {u"1\u00a02", false, 0},
        {u"1_0", false, 0},
        {u"++1", false, 0},
        {u"+-1", false, 0},
        {u"1x", false, 0},
        {u"", false, 0},
        {u" ", false, 0},
        {u"\u3000", false, 0},
    };
    const AppBackend backend;
    for (const Case& item : cases) {
        const QString text = QString::fromUtf16(item.text);
        const QByteArray label = text.toUtf8().toPercentEncoding();

        // BITBYT / PNTNO field.
        const PointResult point = PointCalculator::bitbyteFromPtno(text);
        QVERIFY2(point.ok == item.ok, label.constData());
        if (item.ok) {
            QCOMPARE(point.value, item.value);
        } else {
            QCOMPARE(point.message, invalidMessage);
        }
        if (!item.ok) {
            QVERIFY2(!PointCalculator::ptnoFromBitbyte(text).ok, label.constData());
        }

        // Analog fields: every decimal field, then the INT16 and HEX16 values.
        const QStringList messages{
            QStringLiteral("Limite inferior: valor numerico invalido."),
            QStringLiteral("Limite superior: valor numerico invalido."),
            QStringLiteral("Range inf: valor numerico invalido."),
            QStringLiteral("Range sup: valor numerico invalido."),
            QStringLiteral("Valor: valor numerico invalido."),
        };
        for (qsizetype field = 0; field < messages.size(); ++field) {
            QStringList args{
                QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"), QStringLiteral("5")};
            args[field] = text;
            const QVariantMap result = backend.calculateAnalog(
                args.at(0), args.at(1), args.at(2), args.at(3), args.at(4), QStringLiteral("measured"));
            const QString message = result.value(QStringLiteral("message")).toString();
            // A valid number can still fail a range rule (e.g. limit 0); only the parse error is checked.
            QVERIFY2((message == messages.at(field)) == !item.ok, label.constData());
        }
        const QVariantMap measured = analogDefault(text, QStringLiteral("measured"));
        if (item.ok) {
            QVERIFY2(measured.value(QStringLiteral("ok")).toBool(), label.constData());
            QCOMPARE(measured.value(QStringLiteral("measured")).toDouble(), static_cast<double>(item.value));
        }
        for (const char* mode : {"raw_int16", "raw_hex16"}) {
            const QVariantMap raw = analogDefault(text, QString::fromLatin1(mode));
            QVERIFY2(raw.value(QStringLiteral("ok")).toBool() == item.ok, label.constData());
            if (item.ok) {
                QCOMPARE(raw.value(QStringLiteral("rawInt")).toInt(), item.value);
            } else {
                QCOMPARE(raw.value(QStringLiteral("message")).toString(),
                    QString::fromLatin1(mode) == QStringLiteral("raw_int16") ? QStringLiteral("INT16 deve ser um inteiro entre -32768 e 32767.") : QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff."));
            }
        }
    }

    // Decimal and hex fields keep their separator, 0x prefix and hex letters; no exponent, "inf" or "nan".
    for (const char16_t* text : {u"\u00a01,5\t", u" 1.5 ", u"+1.5", u"1.50"}) {
        const QVariantMap result = analogDefault(QString::fromUtf16(text), QStringLiteral("measured"));
        QVERIFY(result.value(QStringLiteral("ok")).toBool());
        QCOMPARE(result.value(QStringLiteral("measured")).toDouble(), 1.5);
    }
    for (const char16_t* text : {u"1.5.2", u"1,5,2", u"1 ,5", u"\uff11.5", u"1\u066b5", u"1_0.5", u"--1.5", u"abc",
             u"1e3", u"15e-1", u"inf", u"nan", u"0x10", u"."}) {
        const QVariantMap result = analogDefault(QString::fromUtf16(text), QStringLiteral("measured"));
        QVERIFY(!result.value(QStringLiteral("ok")).toBool());
        QCOMPARE(result.value(QStringLiteral("message")).toString(), QStringLiteral("Valor: valor numerico invalido."));
    }
    const QVariantMap hex = analogDefault(QString::fromUtf16(u"\u3000 0x7FfF\u00a0"), QStringLiteral("raw_hex16"));
    QVERIFY(hex.value(QStringLiteral("ok")).toBool());
    QCOMPARE(hex.value(QStringLiteral("rawInt")).toInt(), 32767);
    const QVariantMap half = analogDefault(QStringLiteral(" +,5 "), QStringLiteral("measured"));
    QCOMPARE(half.value(QStringLiteral("measured")).toDouble(), 0.5);
    QCOMPARE(analogDefault(QStringLiteral(".5"), QStringLiteral("measured")).value(QStringLiteral("measured")).toDouble(), 0.5);
    QCOMPARE(analogDefault(QStringLiteral("5."), QStringLiteral("measured")).value(QStringLiteral("measured")).toDouble(), 5.0);
    QCOMPARE(analogDefault(QStringLiteral("+8000"), QStringLiteral("raw_hex16")).value(QStringLiteral("rawInt")).toInt(), -32768);
    QCOMPARE(analogDefault(QStringLiteral("+0Xff"), QStringLiteral("raw_hex16")).value(QStringLiteral("rawInt")).toInt(), 255);
    QCOMPARE(analogDefault(QStringLiteral("-0x0"), QStringLiteral("raw_hex16")).value(QStringLiteral("rawInt")).toInt(), 0);
    for (const char16_t* text : {u"7f ff", u"7f_ff", u"\uff17f", u"0x", u"7g", u"\u0663", u"0x0x10", u"0x+ff", u"0x-1",
             u"\uff46\uff46", u"0x\u0661", u"+-ff", u"x10"}) {
        const QVariantMap result = analogDefault(QString::fromUtf16(text), QStringLiteral("raw_hex16"));
        QVERIFY(!result.value(QStringLiteral("ok")).toBool());
        QCOMPARE(result.value(QStringLiteral("message")).toString(), QStringLiteral("HEX16 deve estar entre 0x0000 e 0xffff."));
    }
}

void CalculatorTests::channelTable()
{
    const QVariantList rows = TableData::channelRows();
    QCOMPARE(rows.size(), 66);
    QCOMPARE(TableProvider().channelRows().size(), 66);

    QHash<QString, QVariantMap> byUtr;
    for (const QVariant& value : rows) {
        const QVariantMap row = value.toMap();
        byUtr.insert(row.value(QStringLiteral("utr")).toString(), row);
    }
    QCOMPARE(byUtr.size(), 66);
    const auto cell = [&byUtr](const char* utr, const char* key) {
        return byUtr.value(QString::fromLatin1(utr)).value(QString::fromLatin1(key)).toString();
    };

    QCOMPARE(cell("UTR501", "canal"), QStringLiteral("1"));
    QCOMPARE(cell("UTR501", "canal_alternativo"), QStringLiteral("129"));
    QCOMPARE(cell("UTR501", "endereco"), QStringLiteral("1"));
    QCOMPARE(cell("UTR501", "protocolo"), QStringLiteral("IEC 60870-5-101"));
    QCOMPARE(cell("UTR501", "tipo_canal"), QStringLiteral("PCI"));
    QCOMPARE(cell("UTR501", "baud"), QStringLiteral("19200"));
    QCOMPARE(cell("UTR501", "ip"), QString());

    QCOMPARE(cell("UTR506", "canal"), QStringLiteral("73"));
    QCOMPARE(cell("UTR506", "endereco"), QStringLiteral("1"));
    QCOMPARE(cell("UTR506", "protocolo"), QStringLiteral("IEC 60870-5-104"));
    QCOMPARE(cell("UTR506", "tipo_canal"), QStringLiteral("TCP"));
    QCOMPARE(cell("UTR506", "baud"), QString());
    QCOMPARE(cell("UTR506", "ip"), QStringLiteral("172.31.93.14"));
    QCOMPARE(cell("UTR506", "porta"), QStringLiteral("2404"));

    QCOMPARE(cell("UTR506-1", "ip"), QStringLiteral("172.31.93.56"));
    QCOMPARE(cell("SEMD3", "logic"), QStringLiteral("105"));
    QCOMPARE(cell("SEMD3", "canal"), QStringLiteral("71"));

    // Same UTRs, in the same order, as the location table.
    const QVariantList rtuRows = TableData::rtuRows();
    for (qsizetype i = 0; i < rows.size(); ++i) {
        QCOMPARE(rows.at(i).toMap().value(QStringLiteral("utr")), rtuRows.at(i).toMap().value(QStringLiteral("utr")));
        QCOMPARE(rows.at(i).toMap().value(QStringLiteral("logic")), rtuRows.at(i).toMap().value(QStringLiteral("logic")));
    }
}

// The CSV files (embedded in the app) and the compiled fallback in TableData.cpp must change together.
void CalculatorTests::compiledTablesMatchCsv()
{
    const QString dataDir = QStringLiteral(NMR5_SOURCE_DIR "/data/");
    QString error;
    QCOMPARE(TableData::rtuRowsFromCsv(dataDir + QStringLiteral("rtu_rows.csv"), &error), TableData::rtuRows());
    QCOMPARE(error, QString());
    QCOMPARE(TableData::cableRowsFromCsv(dataDir + QStringLiteral("cable_rows.csv"), &error), TableData::cableRows());
    QCOMPARE(error, QString());
    QCOMPARE(
        TableData::channelRowsFromCsv(dataDir + QStringLiteral("rtu_channel_rows.csv"), &error),
        TableData::channelRows());
    QCOMPARE(error, QString());
}

// The Laranja/Violeta group rows open into their 9 conductors (doc 6006-DC-7199-E).
void CalculatorTests::cableGroupsExpand()
{
    const QStringList colors{
        QStringLiteral("Azul/Preto"), QStringLiteral("Vermelho/Branco"), QStringLiteral("Cinza/Preto"),
        QStringLiteral("Amarelo/Branco"), QStringLiteral("Verde/Preto"), QStringLiteral("Marrom/Branco"),
        QStringLiteral("Preto/Preto"), QStringLiteral("Branco/Branco"), QStringLiteral("Ciano/-")};
    QHash<QString, QVariantMap> byWire;
    int groups = 0;
    for (const QVariant& value : TableData::cableRows()) {
        const QVariantMap group = value.toMap();
        const QVariantList children = group.value(QStringLiteral("children")).toList();
        const bool isGroup = group.value(QStringLiteral("fio")).toString().contains(QLatin1Char('-'));
        QCOMPARE(!children.isEmpty(), isGroup);
        QVERIFY(!group.contains(QStringLiteral("child")));
        if (!isGroup) {
            continue;
        }
        ++groups;
        QCOMPARE(children.size(), 9);
        const QStringList pares = group.value(QStringLiteral("par")).toString().split(QLatin1Char('-'));
        const QStringList fios = group.value(QStringLiteral("fio")).toString().split(QLatin1Char('-'));
        for (int i = 0; i < 9; ++i) {
            const QVariantMap child = children.at(i).toMap();
            const auto text = [&child](const char* key) { return child.value(QString::fromLatin1(key)).toString(); };
            QVERIFY(child.value(QStringLiteral("child")).toBool());
            QVERIFY(!child.contains(QStringLiteral("children")));
            QCOMPARE(text("cor") + QLatin1Char('/') + text("pb"), colors.at(i));
            QCOMPARE(text("par"), i < 8 ? QString::number(pares.first().toInt() + (i / 2)) : QStringLiteral("-"));
            QCOMPARE(text("fio").size(), 2);
            QCOMPARE(text("fio").toInt(), fios.first().toInt() + i);
            QCOMPARE(text("anilha"), group.value(QStringLiteral("anilha")).toString());
            QCOMPARE(text("corAnilha"), group.value(QStringLiteral("corAnilha")).toString());
            byWire.insert(text("fio"), child);
        }
        // First and last conductor are the ends of the group's ranges.
        QCOMPARE(children.first().toMap().value(QStringLiteral("fio")).toString(), fios.first());
        QCOMPARE(children.last().toMap().value(QStringLiteral("fio")).toString(), fios.last());
        QCOMPARE(children.at(7).toMap().value(QStringLiteral("par")).toString(), pares.last());
    }
    QCOMPARE(groups, 6);
    QCOMPARE(byWire.size(), 54);

    const QVariantMap wire95 = byWire.value(QStringLiteral("95"));
    QCOMPARE(wire95.value(QStringLiteral("cor")).toString(), QStringLiteral("Verde"));
    QCOMPARE(wire95.value(QStringLiteral("pb")).toString(), QStringLiteral("Preto"));
    QCOMPARE(wire95.value(QStringLiteral("par")).toString(), QStringLiteral("35"));
    QCOMPARE(wire95.value(QStringLiteral("anilha")).toString(), QStringLiteral("I"));
    QCOMPARE(wire95.value(QStringLiteral("corAnilha")).toString(), QStringLiteral("Violeta"));
    const QVariantMap wire09 = byWire.value(QStringLiteral("09"));
    QCOMPARE(wire09.value(QStringLiteral("cor")).toString(), QStringLiteral("Ciano"));
    QCOMPARE(wire09.value(QStringLiteral("par")).toString(), QStringLiteral("-"));
    QCOMPARE(wire09.value(QStringLiteral("corAnilha")).toString(), QStringLiteral("Violeta"));

    // Opening one group puts its 9 conductors, as rows of their own, right below it; closing removes them.
    const QVariantList closed = TableData::cableRows();
    QCOMPARE(closed.size(), 42);
    const QString groupText = closed.at(36).toMap().value(QStringLiteral("text")).toString();
    QCOMPARE(groupText, QStringLiteral("- - 17-20 51-59 i laranja"));
    const TableProvider provider;
    const QVariantList open = provider.expandedRows(closed, {{groupText, true}});
    QCOMPARE(open.size(), 51);
    QCOMPARE(open.mid(0, 37), closed.mid(0, 37));
    QCOMPARE(open.mid(37, 9), closed.at(36).toMap().value(QStringLiteral("children")).toList());
    QCOMPARE(open.at(37).toMap().value(QStringLiteral("fio")).toString(), QStringLiteral("51"));
    QCOMPARE(open.at(45).toMap().value(QStringLiteral("cor")).toString(), QStringLiteral("Ciano"));
    QCOMPARE(open.mid(46), closed.mid(37));
    QCOMPARE(provider.expandedRows(closed, {{groupText, false}}).size(), 42);
    QCOMPARE(provider.expandedRows(closed, {}), closed);

    // Last group (pares 37-40, fios 01-09): its rows are appended after it, wires zero-padded.
    const QString lastText = closed.last().toMap().value(QStringLiteral("text")).toString();
    QCOMPARE(lastText, QStringLiteral("- - 37-40 01-09 ii violeta"));
    const QVariantList lastOpen = provider.expandedRows(closed, {{lastText, true}});
    QCOMPARE(lastOpen.size(), 51);
    const QVariantMap firstWire = lastOpen.at(42).toMap();
    QCOMPARE(firstWire.value(QStringLiteral("cor")).toString(), QStringLiteral("Azul"));
    QCOMPARE(firstWire.value(QStringLiteral("pb")).toString(), QStringLiteral("Preto"));
    QCOMPARE(firstWire.value(QStringLiteral("par")).toString(), QStringLiteral("37"));
    QCOMPARE(firstWire.value(QStringLiteral("fio")).toString(), QStringLiteral("01"));
    const QVariantMap lastWire = lastOpen.at(50).toMap();
    QCOMPARE(lastWire.value(QStringLiteral("cor")).toString(), QStringLiteral("Ciano"));
    QCOMPARE(lastWire.value(QStringLiteral("par")).toString(), QStringLiteral("-"));
    QCOMPARE(lastWire.value(QStringLiteral("fio")).toString(), QStringLiteral("09"));
    QCOMPARE(lastOpen.at(49).toMap().value(QStringLiteral("par")).toString(), QStringLiteral("40"));
    // Both groups open: 42 + 2 x 9.
    QCOMPARE(provider.expandedRows(closed, {{groupText, true}, {lastText, true}}).size(), 60);
}

void CalculatorTests::searchCoversEveryColumn()
{
    // Channel table: protocol type, IP and port columns; case and outer spaces do not matter.
    const QVariantList channels = TableData::channelRows();
    const QVariantList tcp = TableData::filteredRows(channels, QStringLiteral("  TcP "));
    QCOMPARE(tcp.size(), 2);
    QCOMPARE(tcp.at(0).toMap().value(QStringLiteral("utr")).toString(), QStringLiteral("UTR506"));
    QCOMPARE(tcp.at(1).toMap().value(QStringLiteral("utr")).toString(), QStringLiteral("UTR506-1"));
    QCOMPARE(TableData::filteredRows(channels, QStringLiteral("172.31.93.56")).size(), 1);
    QCOMPARE(TableData::filteredRows(channels, QStringLiteral("2404")).size(), 2);
    QCOMPARE(TableData::filteredRows(channels, QString()), channels);
    QCOMPARE(TableData::filteredRows(channels, QStringLiteral("   ")), channels);
    QVERIFY(TableData::filteredRows(channels, QStringLiteral("nao existe")).isEmpty());
    QCOMPARE(TableProvider().filteredRows(channels, QStringLiteral("tcp")), tcp);

    // UTR table: last column.
    QCOMPARE(TableData::filteredRows(TableData::rtuRows(), QStringLiteral("utr506-1")).size(), 1);

    // Cable table: wire 55 exists only as a conductor of the group 51-59, so the group row stays,
    // with its conductors, and opens as before.
    TableProvider provider;
    provider.setSearchText(QStringLiteral("55"));
    const QVariantList found = provider.filteredCableRows();
    QCOMPARE(found.size(), 1);
    QCOMPARE(found.at(0).toMap().value(QStringLiteral("fio")).toString(), QStringLiteral("51-59"));
    QCOMPARE(found.at(0).toMap().value(QStringLiteral("children")).toList().size(), 9);
    // "ciano": the 4 single rows and the 6 groups (each has a Ciano conductor).
    QCOMPARE(TableData::filteredRows(TableData::cableRows(), QStringLiteral("CIANO")).size(), 10);
}

void CalculatorTests::copiedRowsText()
{
    const QStringList keys{QStringLiteral("utr"), QStringLiteral("som"), QStringLiteral("logic")};
    const QStringList headers{QStringLiteral("UTR"), QStringLiteral("SOM"), QStringLiteral("Logic")};
    const QVariantList rows = TableData::rtuRows().mid(0, 2);

    // One row: cells in the order of the keys, TAB between them, no line break at the end.
    QCOMPARE(TableData::rowsText(rows.mid(0, 1), keys), QStringLiteral("UTR501\tA01R01\t1"));
    // Several rows: one line each.
    QCOMPARE(TableData::rowsText(rows, keys), QStringLiteral("UTR501\tA01R01\t1\nUTR502\tA02R01\t2"));
    // With header: the column titles are the first line.
    QCOMPARE(
        TableData::rowsText(rows, keys, headers),
        QStringLiteral("UTR\tSOM\tLogic\nUTR501\tA01R01\t1\nUTR502\tA02R01\t2"));
    QCOMPARE(TableProvider().rowsText(rows, keys, headers), TableData::rowsText(rows, keys, headers));

    // TAB and line breaks inside a value (or a header) become one space, so the columns stay aligned.
    const QVariantList dirty{QVariantMap{
        {QStringLiteral("a"), QStringLiteral("x\ty")},
        {QStringLiteral("b"), QStringLiteral("l1\r\nl2\nl3\rl4")},
        {QStringLiteral("n"), 7},
    }};
    QCOMPARE(
        TableData::rowsText(
            dirty,
            {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("missing"), QStringLiteral("n")},
            {QStringLiteral("A\tA"), QStringLiteral("B"), QStringLiteral("M"), QStringLiteral("N")}),
        QStringLiteral("A A\tB\tM\tN\nx y\tl1 l2 l3 l4\t\t7"));

    // A conductor row of an open cable group copies like any other row; empty cells stay as columns.
    const QStringList cableKeys{
        QStringLiteral("cor"), QStringLiteral("pb"), QStringLiteral("par"),
        QStringLiteral("fio"), QStringLiteral("anilha"), QStringLiteral("corAnilha")};
    const QVariantList children = TableData::cableRows().at(36).toMap().value(QStringLiteral("children")).toList();
    QCOMPARE(TableData::rowsText(children.mid(8, 1), cableKeys), QStringLiteral("Ciano\t-\t-\t59\tI\tLaranja"));
    QCOMPARE(
        TableData::rowsText(TableData::channelRows().mid(0, 1), {QStringLiteral("utr"), QStringLiteral("ip"), QStringLiteral("porta")}),
        QStringLiteral("UTR501\t\t"));

    QCOMPARE(TableData::rowsText({}, keys), QString());
    QCOMPARE(TableData::rowsText({}, keys, headers), QStringLiteral("UTR\tSOM\tLogic"));
}

void CalculatorTests::analogDisplayText()
{
    // Values with 6 significant digits ("%.6g") and the status line of the Java and Python apps.
    const QVariantMap normal = analogDefault(QStringLiteral("5"), QStringLiteral("measured"));
    QCOMPARE(normal.value(QStringLiteral("currentText")).toString(), QStringLiteral("12"));
    QCOMPARE(normal.value(QStringLiteral("biasText")).toString(), QStringLiteral("-2.5"));
    QCOMPARE(normal.value(QStringLiteral("scaleText")).toString(), QStringLiteral("10"));
    QCOMPARE(normal.value(QStringLiteral("status")).toString(), QStringLiteral("12 mA | 50.0% range | 60.0% raw"));
    const QVariantMap third = analogDefault(QStringLiteral("3.333333333"), QStringLiteral("measured"));
    QCOMPARE(third.value(QStringLiteral("measuredText")).toString(), QStringLiteral("3.33333"));
    QCOMPARE(third.value(QStringLiteral("currentText")).toString(), QStringLiteral("9.33333"));
    QCOMPARE(AppBackend().calculateAnalog(QStringLiteral("4"), QStringLiteral("20"), QStringLiteral("0"),
                 QStringLiteral("1000000"), QStringLiteral("123456"), QStringLiteral("measured"))
                 .value(QStringLiteral("scaleText")).toString(),
        QStringLiteral("1e+06"));

    // Out of scale: the status starts with "FORA ESCALA | ".
    const QVariantMap high = analogDefault(QStringLiteral("11"), QStringLiteral("measured"));
    QVERIFY(high.value(QStringLiteral("outOfScale")).toBool());
    QCOMPARE(high.value(QStringLiteral("status")).toString(),
        QStringLiteral("FORA ESCALA | 21.6 mA | 110.0% range | 108.0% raw"));

    // A number too big for a double is "not finite", as in Python and Java.
    const QVariantMap huge = AppBackend().calculateAnalog(QStringLiteral("1") + QString(400, QLatin1Char('0')),
        QStringLiteral("20"), QStringLiteral("0"), QStringLiteral("10"), QStringLiteral("5"), QStringLiteral("measured"));
    QCOMPARE(huge.value(QStringLiteral("message")).toString(),
        QStringLiteral("Limite inferior: valor deve ser um numero finito."));
}

void CalculatorTests::searchIgnoresAccents()
{
    QCOMPARE(TableData::searchKey(QStringLiteral("Força ÁREA Conexão")), QStringLiteral("forca area conexao"));
    // The data has "Casa de Forca": typed with or without the cedilla it finds the same rows.
    const QVariantList plain = TableData::filteredRows(TableData::rtuRows(), QStringLiteral("forca"));
    QVERIFY(!plain.isEmpty());
    QCOMPARE(TableData::filteredRows(TableData::rtuRows(), QStringLiteral("Força")), plain);
    TableProvider provider;
    provider.setSearchText(QStringLiteral("FORÇA"));
    QCOMPARE(provider.filteredRtuRows(), plain);
}

namespace {

// NMR5 SCADA reading of an analog point: eng = BIAS + (SCALE - BIAS) * INT16 / 32767.
double scadaEngineering(double bias, double scale, int raw)
{
    return bias + (scale - bias) * raw / AnalogCalculator::RawMax;
}

// Vectors from the original Excel calculator (Plan1) and the DB4 table RANGER_SOANLG.
void scadaCases()
{
    QTest::addColumn<double>("limInf");
    QTest::addColumn<double>("limSup");
    QTest::addColumn<double>("rangeInf");
    QTest::addColumn<double>("rangeSup");
    QTest::addColumn<double>("bias");
    QTest::addColumn<double>("scale");
    QTest::newRow("4-20 mA 0..100") << 4.0 << 20.0 << 0.0 << 100.0 << -25.0 << 100.0;
    QTest::newRow("4-20 mA 0..80") << 4.0 << 20.0 << 0.0 << 80.0 << -20.0 << 80.0;
    QTest::newRow("4-20 mA -10..10") << 4.0 << 20.0 << -10.0 << 10.0 << -15.0 << 10.0;
    QTest::newRow("0-20 mA -36..36") << 0.0 << 20.0 << -36.0 << 36.0 << -36.0 << 36.0;
    QTest::newRow("0-20 mA 0..100") << 0.0 << 20.0 << 0.0 << 100.0 << 0.0 << 100.0;
    QTest::newRow("bipolar -20..20 mA -100..100") << -20.0 << 20.0 << -100.0 << 100.0 << 0.0 << 100.0;
}

} // namespace

void CalculatorTests::analogScadaBiasScale_data()
{
    scadaCases();
}

void CalculatorTests::analogScadaBiasScale()
{
    QFETCH(double, limInf);
    QFETCH(double, limSup);
    QFETCH(double, rangeInf);
    QFETCH(double, rangeSup);
    QFETCH(double, bias);
    QFETCH(double, scale);
    const AnalogResult result
        = AnalogCalculator::calculate(limInf, limSup, rangeInf, rangeSup, rangeInf, AnalogInputMode::Measured, limInf < 0.0);
    QVERIFY(result.ok);
    QVERIFY2(std::abs(result.bias - bias) <= 1e-9 && std::abs(result.scale - scale) <= 1e-9,
        qPrintable(QStringLiteral("expected BIAS %1 SCALE %2, got BIAS %3 SCALE %4")
                       .arg(bias).arg(scale).arg(result.bias).arg(result.scale)));
}

void CalculatorTests::analogScadaRoundTrip_data()
{
    scadaCases();
}

void CalculatorTests::analogScadaRoundTrip()
{
    QFETCH(double, limInf);
    QFETCH(double, limSup);
    QFETCH(double, rangeInf);
    QFETCH(double, rangeSup);
    const bool bipolar = limInf < 0.0;
    for (const double measured : {rangeInf, rangeSup}) {
        const AnalogResult result
            = AnalogCalculator::calculate(limInf, limSup, rangeInf, rangeSup, measured, AnalogInputMode::Measured, bipolar);
        QVERIFY(result.ok);
        if (measured == rangeSup) {
            QCOMPARE(result.rawInt, AnalogCalculator::RawMax);
        } else if (bipolar) {
            // Spreadsheet: negative counts are ROUNDDOWN(mA/20*32768), so -20 mA is -32768.
            QCOMPARE(result.rawInt, AnalogCalculator::RawMin);
        }
        // The SCADA must read the engineering value back within one INT16 count.
        const double back = scadaEngineering(result.bias, result.scale, result.rawInt);
        const double count = std::abs(result.scale - result.bias) / AnalogCalculator::RawMax;
        QVERIFY2(std::abs(back - measured) <= count + 1e-9,
            qPrintable(QStringLiteral("eng %1 -> INT16 %2 -> SCADA reads %3").arg(measured).arg(result.rawInt).arg(back)));
    }
}

void CalculatorTests::analogSpreadsheetTable()
{
    // Plan1 rows 12-16 of the original calculator: 4-20 mA, unipolar, 0..80.
    const struct {
        double eng;
        double ma;
        int raw;
    } rows[] = {{0, 4, 6553}, {20, 8, 13106}, {40, 12, 19660}, {60, 16, 26213}, {80, 20, 32767}};
    for (const auto& row : rows) {
        const AnalogResult result = AnalogCalculator::calculate(4.0, 20.0, 0.0, 80.0, row.eng, AnalogInputMode::Measured);
        QVERIFY(result.ok);
        expectNear(result.current, row.ma, 1e-9);
        QCOMPARE(result.rawInt, row.raw);
        expectNear(result.bias, -20.0, 1e-9);
        expectNear(result.scale, 80.0, 1e-9);
    }
    const QVariantMap shown = AppBackend().calculateAnalog(QStringLiteral("4"), QStringLiteral("20"),
        QStringLiteral("0"), QStringLiteral("100"), QStringLiteral("50"), QStringLiteral("measured"));
    QCOMPARE(shown.value(QStringLiteral("biasText")).toString(), QStringLiteral("-25"));
    QCOMPARE(shown.value(QStringLiteral("scaleText")).toString(), QStringLiteral("100"));
}

void CalculatorTests::analogScaleIsRangeSup()
{
    // Extreme range: SCALE is Range sup exactly (1.5.0 rebuilt it as BIAS + slope and lost it).
    const AnalogResult unipolar
        = AnalogCalculator::calculate(4.0, 20.0, -1e16, 0.1, 0.0, AnalogInputMode::Measured);
    QVERIFY(unipolar.ok);
    QCOMPARE(unipolar.scale, 0.1);
    const AnalogResult bipolar
        = AnalogCalculator::calculate(-20.0, 20.0, -1e16, 0.1, 0.0, AnalogInputMode::Measured, true);
    QVERIFY(bipolar.ok);
    QCOMPARE(bipolar.scale, 0.1);
    const QVariantMap shown = AppBackend().calculateAnalog(QStringLiteral("4"), QStringLiteral("20"),
        QStringLiteral("-10000000000000000"), QStringLiteral("0.1"), QStringLiteral("0"), QStringLiteral("measured"));
    QCOMPARE(shown.value(QStringLiteral("scaleText")).toString(), QStringLiteral("0.1"));
}

void CalculatorTests::analogBipolarEncoding()
{
    // Bipolar: 0-20 mA transducer used from -20 to +20 mA, INT16 -32768..32767 (spreadsheet Plan1 B3 and column C).
    const struct {
        double eng;
        double ma;
        int raw;
    } rows[] = {{-100, -20, -32768}, {-50, -10, -16384}, {-0.01, -0.002, -3}, {0, 0, 0}, {50, 10, 16383}, {100, 20, 32767}};
    for (const auto& row : rows) {
        const AnalogResult result
            = AnalogCalculator::calculate(-20.0, 20.0, -100.0, 100.0, row.eng, AnalogInputMode::Measured, true);
        QVERIFY(result.ok);
        expectNear(result.current, row.ma, 1e-9);
        QCOMPARE(result.rawInt, row.raw);
        QVERIFY(!result.outOfScale);
    }
    QVERIFY(AnalogCalculator::calculate(-20.0, 20.0, -100.0, 100.0, 100.1, AnalogInputMode::Measured, true).outOfScale);
    QVERIFY(AnalogCalculator::calculate(-20.0, 20.0, -100.0, 100.0, -100.1, AnalogInputMode::Measured, true).outOfScale);
    // Every 0.1 mA from -20 to 20 against the spreadsheet formula (Web parity vector).
    for (int tenths = -200; tenths <= 200; ++tenths) {
        const double ma = tenths / 10.0;
        const int expected = ma > 0 ? int(std::floor(ma / 20 * 32767)) : int(std::trunc(ma / 20 * 32768));
        const int got = AnalogCalculator::calculate(-20.0, 20.0, -80.0, 80.0, ma, AnalogInputMode::CurrentMa, true).rawInt;
        QVERIFY2(got == expected, qPrintable(QStringLiteral("%1 mA: %2, expected %3").arg(ma).arg(got).arg(expected)));
    }

    // A typed negative count goes back over 32768: -32768 is -20 mA, -80 and -100% (Web parity vector).
    for (const AnalogInputMode mode : {AnalogInputMode::RawInt16, AnalogInputMode::RawHex16}) {
        const AnalogResult lowest = AnalogCalculator::calculate(-20.0, 20.0, -80.0, 80.0, -32768, mode, true);
        QVERIFY(lowest.ok);
        QCOMPARE(lowest.current, -20.0);
        QCOMPARE(lowest.measured, -80.0);
        QCOMPARE(lowest.rawPercent, -100.0);
        QVERIFY(!lowest.outOfScale);
    }
    // Unipolar keeps 32767 on both sides and a negative count is out of scale (desktop rule, Web parity vector).
    const AnalogResult unipolar = AnalogCalculator::calculate(0.0, 20.0, 0.0, 100.0, -10.0, AnalogInputMode::CurrentMa);
    QCOMPARE(unipolar.rawInt, -16383);
    QVERIFY(unipolar.outOfScale);
    QVERIFY(AnalogCalculator::calculate(4.0, 20.0, 0.0, 100.0, -32768, AnalogInputMode::RawInt16).outOfScale);
    // Bipolar needs symmetric current limits.
    QCOMPARE(AnalogCalculator::calculate(4.0, 20.0, 0.0, 80.0, 1.0, AnalogInputMode::Measured, true).error,
        QStringLiteral("Faixa bipolar: limites de corrente devem ser simetricos (ex.: -20 e 20 mA)."));
}

namespace {

QVariantMap update(const char* transducer, const char* polarity, const char* limInf, const char* limSup,
    const QString& rangeInf, const QString& rangeSup, const QString& bias, const QString& scale, const char* edited,
    const char* mode, const QString& value)
{
    return AppBackend().analogUpdate(QLatin1String(transducer), QLatin1String(polarity), QLatin1String(limInf),
        QLatin1String(limSup), rangeInf, rangeSup, bias, scale, QLatin1String(edited), QLatin1String(mode), value);
}

// Limits of a named transducer, as the window sets them.
const char* lowLimit(const char* transducer, const char* polarity)
{
    return QLatin1String(polarity) == QLatin1String("bipolar") ? "-20"
        : QLatin1String(transducer) == QLatin1String("4-20") ? "4" : "0";
}

QVariantMap updateRange(const char* transducer, const char* polarity, double rangeInf, double rangeSup,
    const char* mode = "measured", const QString& value = QStringLiteral("0"))
{
    return update(transducer, polarity, lowLimit(transducer, polarity), "20", QString::number(rangeInf),
        QString::number(rangeSup), QString(), QString(), "range", mode, value);
}

QString text(const QVariantMap& map, const char* key)
{
    return map.value(QLatin1String(key)).toString();
}

} // namespace

void CalculatorTests::updateLimitsPerTransducer()
{
    AppBackend backend;
    const auto transducer = [&backend](const char* low, const char* high, const char* polarity) {
        return backend.transducerFor(QLatin1String(low), QLatin1String(high), QLatin1String(polarity));
    };
    QCOMPARE(transducer("4", "20", "unipolar"), QStringLiteral("4-20"));
    QCOMPARE(transducer("0", "20", "unipolar"), QStringLiteral("0-20"));
    QCOMPARE(transducer("0,0", " 20 ", "unipolar"), QStringLiteral("0-20"));
    QCOMPARE(transducer("2", "20", "unipolar"), QStringLiteral("outro"));
    QCOMPARE(transducer("4", "10", "unipolar"), QStringLiteral("outro"));
    QCOMPARE(transducer("abc", "20", "unipolar"), QStringLiteral("outro"));
    QCOMPARE(transducer("-20", "20", "bipolar"), QStringLiteral("0-20"));
    QCOMPARE(transducer("-10", "10", "bipolar"), QStringLiteral("outro"));
    QCOMPARE(transducer("4", "20", "bipolar"), QStringLiteral("outro"));

    QCOMPARE(updateRange("0-20", "bipolar", 0, 100).value(QStringLiteral("rawMin")).toInt(), -32768);
    QCOMPARE(updateRange("4-20", "unipolar", 0, 100).value(QStringLiteral("rawMin")).toInt(), 0);
    QCOMPARE(text(update("4-20", "bipolar", "4", "20", "0", "80", QString(), QString(), "range", "measured",
                      QStringLiteral("1")),
                 "message"),
        QStringLiteral("Faixa bipolar: limites de corrente devem ser simetricos (ex.: -20 e 20 mA)."));
    QCOMPARE(text(updateRange("1-5", "unipolar", 0, 100), "message"), QStringLiteral("Transdutor invalido."));
    QCOMPARE(text(updateRange("4-20", "tripolar", 0, 100), "message"), QStringLiteral("Faixa invalida (unipolar ou bipolar)."));
    QCOMPARE(text(updateRange("4-20", "unipolar", 0, 100), "biasText"), QStringLiteral("-25"));
    QCOMPARE(text(updateRange("0-20", "bipolar", -100, 100), "biasText"), QStringLiteral("0"));
    QCOMPARE(text(updateRange("0-20", "bipolar", -100, 100), "scaleText"), QStringLiteral("100"));
    // Typed limits ("outro") still calculate forward: 1-5 mA, 0..100.
    const QVariantMap custom = update("outro", "unipolar", "1", "5", "0", "100", QString(), QString(), "range",
        "current_ma", QStringLiteral("3"));
    QCOMPARE(text(custom, "measuredText"), QStringLiteral("50"));
    QCOMPARE(text(custom, "biasText"), QStringLiteral("-25"));
    QCOMPARE(text(custom, "scaleText"), QStringLiteral("100"));
}

void CalculatorTests::updateInverseBiasScale_data()
{
    QTest::addColumn<QString>("transducer");
    QTest::addColumn<QString>("polarity");
    QTest::addColumn<QString>("bias");
    QTest::addColumn<QString>("scale");
    QTest::addColumn<QString>("rangeInf");
    QTest::addColumn<QString>("rangeSup");
    // 4-20: max = SCALE, min = (4*BIAS + SCALE)/5; 0-20: min = BIAS, max = SCALE; bipolar: min = 2*BIAS - SCALE.
    QTest::newRow("DB4 4-20 -25/100") << "4-20" << "unipolar" << "-25" << "100" << "0" << "100";
    QTest::newRow("Plan1 4-20 -20/80") << "4-20" << "unipolar" << "-20" << "80" << "0" << "80";
    QTest::newRow("4-20 -15/10") << "4-20" << "unipolar" << "-15" << "10" << "-10" << "10";
    QTest::newRow("0-20 -36/36") << "0-20" << "unipolar" << "-36" << "36" << "-36" << "36";
    QTest::newRow("0-20 0/100") << "0-20" << "unipolar" << "0" << "100" << "0" << "100";
    QTest::newRow("bipolar 0/100") << "0-20" << "bipolar" << "0" << "100" << "-100" << "100";
    QTest::newRow("0-20 -36/80 (Web)") << "0-20" << "unipolar" << "-36" << "80" << "-36" << "80";
    QTest::newRow("comma decimal") << "4-20" << "unipolar" << "-2,5" << "10" << "0" << "10";
    QTest::newRow("10 digits") << "4-20" << "unipolar" << "-25.123456789" << "100" << "-0.0987654312" << "100";
}

void CalculatorTests::updateInverseBiasScale()
{
    QFETCH(QString, transducer);
    QFETCH(QString, polarity);
    QFETCH(QString, bias);
    QFETCH(QString, scale);
    QFETCH(QString, rangeInf);
    QFETCH(QString, rangeSup);
    const QString low = QLatin1String(lowLimit(transducer.toLatin1().constData(), polarity.toLatin1().constData()));
    // Range fields hold stale text: BIAS/SCALE are being typed, so they define the scale.
    const QVariantMap map = AppBackend().analogUpdate(transducer, polarity, low, QStringLiteral("20"),
        QStringLiteral("999"), QStringLiteral("x"), bias, scale, QStringLiteral("bias_scale"), QStringLiteral("measured"),
        QStringLiteral("1"));
    QVERIFY2(map.value(QStringLiteral("ok")).toBool(), qPrintable(text(map, "message")));
    QCOMPARE(text(map, "rangeInfText"), rangeInf);
    QCOMPARE(text(map, "rangeSupText"), rangeSup);
    // And the forward path gives back the same BIAS and SCALE.
    const QVariantMap forward = AppBackend().analogUpdate(transducer, polarity, low, QStringLiteral("20"), rangeInf,
        rangeSup, QString(), QString(), QStringLiteral("range"), QStringLiteral("measured"), QStringLiteral("1"));
    expectNear(forward.value(QStringLiteral("bias")).toDouble(), QString(bias).replace(QLatin1Char(','), QLatin1Char('.')).toDouble(), 1e-9);
    expectNear(forward.value(QStringLiteral("scale")).toDouble(), scale.toDouble(), 1e-9);
}

void CalculatorTests::updateInverseErrors()
{
    const auto message = [](const QString& bias, const QString& scale) {
        return text(update("4-20", "unipolar", "4", "20", QStringLiteral("0"), QStringLiteral("100"), bias, scale,
                        "bias_scale", "measured", QStringLiteral("50")),
            "message");
    };
    QCOMPARE(message(QStringLiteral("10"), QStringLiteral("10")), QStringLiteral("Range superior deve ser diferente do inferior"));
    QCOMPARE(message(QStringLiteral("abc"), QStringLiteral("10")), QStringLiteral("BIAS: valor numerico invalido."));
    QCOMPARE(message(QStringLiteral("-25"), QStringLiteral("-")), QStringLiteral("SCALE: valor numerico invalido."));
    // Typed limits: the same BIAS/SCALE fit many current ranges, so there is no inverse.
    QCOMPARE(text(update("outro", "unipolar", "2", "20", QStringLiteral("0"), QStringLiteral("100"),
                      QStringLiteral("-5"), QStringLiteral("100"), "bias_scale", "measured", QStringLiteral("50")),
                 "message"),
        QStringLiteral("BIAS/SCALE → Range so com transdutor 4-20 ou 0-20 mA escolhido."));
    QCOMPARE(text(update("4-20", "unipolar", "4", "20", QStringLiteral("0"), QStringLiteral("x"), QString(), QString(),
                      "range", "measured", QStringLiteral("50")),
                 "message"),
        QStringLiteral("Range sup: valor numerico invalido."));
    QCOMPARE(text(update("4-20", "unipolar", "4", "abc", QStringLiteral("0"), QStringLiteral("100"), QString(),
                      QString(), "range", "measured", QStringLiteral("50")),
                 "message"),
        QStringLiteral("Limite superior: valor numerico invalido."));
}

void CalculatorTests::updateEveryValueField()
{
    // 4-20 mA, 0..100: any of the four value fields gives the other three.
    const auto at = [](const char* mode, const char* value) {
        return updateRange("4-20", "unipolar", 0, 100, mode, QLatin1String(value));
    };
    const QVariantMap measured = at("measured", "75");
    QCOMPARE(text(measured, "currentText"), QStringLiteral("16"));
    QCOMPARE(text(measured, "rawIntText"), QStringLiteral("26213"));
    QCOMPARE(text(measured, "rawHex"), QStringLiteral("0x6665"));
    const QVariantMap current = at("current_ma", "16");
    QCOMPARE(text(current, "measuredText"), QStringLiteral("75"));
    QCOMPARE(text(current, "rawIntText"), QStringLiteral("26213"));
    // A count is read as the SCADA reads it (eng -> INT16 truncates, so 75 comes back within one count).
    const QVariantMap raw = at("raw_int16", "26213");
    QCOMPARE(text(raw, "measuredText"), QStringLiteral("74.9977"));
    QCOMPARE(text(raw, "currentText"), QStringLiteral("15.9996"));
    QCOMPARE(text(raw, "rawHex"), QStringLiteral("0x6665"));
    const QVariantMap hex = at("raw_hex16", "6665");
    QCOMPARE(text(hex, "measuredText"), QStringLiteral("74.9977"));
    QCOMPARE(text(hex, "rawIntText"), QStringLiteral("26213"));
    // Web parity vectors (4-20 mA, 0..80): INT16 6553 -> 3.99976 mA, 0x1999; HEX16 7fff -> 20 mA, 32767, 80.
    const QVariantMap low = updateRange("4-20", "unipolar", 0, 80, "raw_int16", QStringLiteral("6553"));
    QCOMPARE(text(low, "currentText"), QStringLiteral("3.99976"));
    QCOMPARE(text(low, "rawHex"), QStringLiteral("0x1999"));
    const QVariantMap top = updateRange("4-20", "unipolar", 0, 80, "raw_hex16", QStringLiteral("7fff"));
    QCOMPARE(text(top, "currentText"), QStringLiteral("20"));
    QCOMPARE(text(top, "rawIntText"), QStringLiteral("32767"));
    QCOMPARE(text(top, "measuredText"), QStringLiteral("80"));
    // Out of int16: INT16 and HEX16 show "--", never a masked count.
    const QVariantMap outside = at("measured", "200");
    QCOMPARE(text(outside, "rawIntText"), QStringLiteral("--"));
    QCOMPARE(text(outside, "rawHex"), QStringLiteral("--"));
    QVERIFY(text(outside, "status").startsWith(QStringLiteral("FORA ESCALA")));

    // eng -> INT16 -> eng stays within one count over the whole range, unipolar and bipolar.
    for (const char* polarity : {"unipolar", "bipolar"}) {
        const bool bipolar = QLatin1String(polarity) == QLatin1String("bipolar");
        for (int step = 0; step <= 200; ++step) {
            const double eng = (bipolar ? -100.0 : 0.0) + step * (bipolar ? 1.0 : 0.5);
            const QVariantMap forward = updateRange(bipolar ? "0-20" : "4-20", polarity, bipolar ? -100 : 0, 100,
                "measured", QString::number(eng));
            const QVariantMap back = updateRange(bipolar ? "0-20" : "4-20", polarity, bipolar ? -100 : 0, 100,
                "raw_int16", text(forward, "rawIntText"));
            const double count = (bipolar ? 100.0 : 125.0) / AnalogCalculator::RawMax;
            QVERIFY2(std::abs(back.value(QStringLiteral("measured")).toDouble() - eng) <= count + 1e-9,
                qPrintable(QStringLiteral("%1 eng %2").arg(QLatin1String(polarity)).arg(eng)));
        }
    }
}

void CalculatorTests::updatePointsUnipolar()
{
    // Plan1 rows 12-16 of the original calculator: 4-20 mA, unipolar, 0..80.
    const QVariantMap map = updateRange("4-20", "unipolar", 0, 80);
    QCOMPARE(text(map, "biasText"), QStringLiteral("-20"));
    QCOMPARE(text(map, "scaleText"), QStringLiteral("80"));
    const QVariantList points = map.value(QStringLiteral("points")).toList();
    QCOMPARE(points.size(), 5);
    const QStringList eng{"0", "20", "40", "60", "80"};
    const QStringList ma{"4", "8", "12", "16", "20"};
    const QList<int> raw{6553, 13106, 19660, 26213, 32767};
    const QStringList hex{"0x1999", "0x3332", "0x4ccc", "0x6665", "0x7fff"};
    for (int i = 0; i < 5; ++i) {
        const QVariantMap point = points.at(i).toMap();
        QCOMPARE(text(point, "engText"), eng.at(i));
        QCOMPARE(text(point, "maText"), ma.at(i));
        QCOMPARE(point.value(QStringLiteral("raw")).toInt(), raw.at(i));
        QCOMPARE(text(point, "hex"), hex.at(i));
        // The SCADA reads the point back within one count.
        QVERIFY(std::abs(point.value(QStringLiteral("scada")).toDouble() - eng.at(i).toDouble()) <= 100.0 / 32767);
    }
}

void CalculatorTests::updatePointsBipolar()
{
    // Bipolar table of the spreadsheet: -max, -50% span, BIAS, +50% span, max.
    const QVariantMap map = updateRange("0-20", "bipolar", -80, 80);
    QCOMPARE(text(map, "biasText"), QStringLiteral("0"));
    QCOMPARE(text(map, "scaleText"), QStringLiteral("80"));
    const QVariantList points = map.value(QStringLiteral("points")).toList();
    QCOMPARE(points.size(), 5);
    const QStringList eng{"-80", "-40", "0", "40", "80"};
    const QStringList ma{"-20", "-10", "0", "10", "20"};
    const QList<int> raw{-32768, -16384, 0, 16383, 32767};
    const QStringList hex{"0x8000", "0xc000", "0x0000", "0x3fff", "0x7fff"};
    const QStringList scada{"-80.0024", "-40.0012", "0", "39.9988", "80"};
    for (int i = 0; i < 5; ++i) {
        const QVariantMap point = points.at(i).toMap();
        QCOMPARE(text(point, "engText"), eng.at(i));
        QCOMPARE(text(point, "maText"), ma.at(i));
        QCOMPARE(point.value(QStringLiteral("raw")).toInt(), raw.at(i));
        QCOMPARE(text(point, "hex"), hex.at(i));
        QCOMPARE(text(point, "scadaText"), scada.at(i));
    }
}

// REGRA_X11.md: (environment, os-release, missing X11 libraries, X server answered) -> backend and message.
void CalculatorTests::displayModeDecision()
{
    using DisplayMode::Backend;
    const QMap<QString, QString> wsl{{QStringLiteral("DISPLAY"), QStringLiteral(":0")},
        {QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("wayland-0")}};
    const QMap<QString, QString> noX{{QStringLiteral("WAYLAND_DISPLAY"), QStringLiteral("wayland-0")}};
    const QString debian = QStringLiteral("PRETTY_NAME=\"Debian GNU/Linux 13 (trixie)\"\nID=debian\n");

    // X11 first when the X server answers; no warning shown then.
    QCOMPARE(DisplayMode::decide(wsl, debian, {}, true).backend, Backend::Xcb);
    QCOMPARE(DisplayMode::decide({{QStringLiteral("DISPLAY"), QStringLiteral(":0")}}, debian, {}, true).backend, Backend::Xcb);

    // No DISPLAY: Wayland with the 3 lines (no "Falta:" label) and the XWayland package of the distro.
    const DisplayMode::Choice fallback = DisplayMode::decide(noX, debian, {}, false);
    QCOMPARE(fallback.backend, Backend::Wayland);
    QCOMPARE(fallback.warning.lines(), QStringList({QStringLiteral("X11 indisponivel; usando Wayland."),
        QStringLiteral("Servidor X nao definido (DISPLAY)"),
        QStringLiteral("Debian GNU/Linux 13 (trixie): sudo apt install xwayland")}));
    QVERIFY(fallback.warning.text().endsWith(
        QStringLiteral("xwayland\nAjuda: https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp#linux-x11-e-wayland")));
    QCOMPARE(DisplayMode::previewWarning(debian), fallback.warning);
    const struct {
        const char* os;
        const char* command;
    } families[] = {
        {"ID=ubuntu\nID_LIKE=debian", "sudo apt install xwayland"},
        {"ID=fedora", "sudo dnf install xorg-x11-server-Xwayland"},
        {"ID=\"rocky\"\nID_LIKE=\"rhel centos fedora\"", "sudo dnf install xorg-x11-server-Xwayland"},
        {"ID=arch", "sudo pacman -S xorg-xwayland"},
        {"ID=manjaro\nID_LIKE=arch", "sudo pacman -S xorg-xwayland"},
        {"ID=\"opensuse-tumbleweed\"\nID_LIKE=\"opensuse suse\"", "sudo zypper install xwayland"},
    };
    for (const auto& item : families) {
        const DisplayMode::Warning w = DisplayMode::decide(noX, QString::fromLatin1(item.os), {}, false).warning;
        QVERIFY2(w.command == QLatin1String(item.command) && w.distro == QStringLiteral("Linux"), item.os);
    }
    // Other distro: only what is missing, no command line.
    QCOMPARE(DisplayMode::decide(noX, QStringLiteral("PRETTY_NAME=\"Void Linux\"\nID=void"), {}, false).warning.lines().size(), 2);

    // X11 libraries missing (dlopen failed): named on line 2, their packages in the command.
    const DisplayMode::Choice libs = DisplayMode::decide(
        wsl, debian, {QStringLiteral("libxcb-cursor.so.0")}, false);
    QCOMPARE(libs.backend, Backend::Wayland);
    QCOMPARE(libs.warning.cause, QStringLiteral("libxcb-cursor.so.0 nao instalada"));
    QCOMPARE(libs.warning.command, QStringLiteral("sudo apt install libxcb-cursor0"));
    const DisplayMode::Warning two = DisplayMode::decide(wsl, QStringLiteral("ID=fedora"),
        {QStringLiteral("libxcb-cursor.so.0"), QStringLiteral("libxcb-shm.so.0")}, false).warning;
    QCOMPARE(two.cause, QStringLiteral("libxcb-cursor.so.0, libxcb-shm.so.0 nao instaladas"));
    QCOMPARE(two.command, QStringLiteral("sudo dnf install xcb-util-cursor libxcb"));
    // DISPLAY set but no X server behind it.
    QCOMPARE(DisplayMode::decide(wsl, debian, {}, false).warning.cause, QStringLiteral("Servidor X sem resposta (DISPLAY=:0)"));

    // The user's QT_QPA_PLATFORM is kept, without warning.
    QMap<QString, QString> user = wsl;
    user.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland"));
    QCOMPARE(DisplayMode::decide(user, debian, {}, true).backend, Backend::User);

    // Neither X11 nor Wayland: error for stderr (exit code 2 in main.cpp).
    const DisplayMode::Choice none = DisplayMode::decide({}, debian, {}, false);
    QCOMPARE(none.backend, Backend::None);
    QVERIFY(none.error.startsWith(QStringLiteral("Sem X11 e sem Wayland. Servidor X nao definido (DISPLAY)")));
}

// REGRA_VISUAL: numbers right, ranges and short codes centered, text left.
void CalculatorTests::tableColumnAlignment()
{
    QCOMPARE(TableData::cellKind(QStringLiteral("6553")), TableData::NumberCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("-0.00152593")), TableData::NumberCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("1.23457e+06")), TableData::NumberCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("127,6")), TableData::NumberCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("0x4ccc")), TableData::CodeCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("0-2047")), TableData::CodeCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("10.0.0.1")), TableData::CodeCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("--")), TableData::EmptyCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("UTR501")), TableData::TextCell);
    QCOMPARE(TableData::cellKind(QStringLiteral("C-D")), TableData::TextCell);
    const int left = Qt::AlignLeft;
    const int right = Qt::AlignRight;
    // UTR, SOM, Logic, Link, Localizacao, Unidade, Cota [m], Eixo.
    QCOMPARE(TableData::columnAlignments(TableData::rtuRows(),
                 {"utr", "som", "logic", "link", "localizacao", "unidade", "cota", "eixo"}),
        QVariantList({left, left, right, right, left, left, right, left}));
}

QTEST_APPLESS_MAIN(CalculatorTests)

#include "calculator_tests.moc"
