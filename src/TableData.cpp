#include "TableData.h"

#include <QFile>
#include <QRegularExpression>
#include <QString>
#include <QTextStream>
#include <QVariantMap>

#include <algorithm>
#include <functional>

namespace {

QVariantMap makeRtuRow(
    const QString& utr,
    const QString& som,
    const QString& logic,
    const QString& link,
    const QString& localizacao,
    const QString& unidade,
    const QString& cota,
    const QString& eixo)
{
    const QString text = QStringList{utr, som, logic, link, localizacao, unidade, cota, eixo}
        .join(QStringLiteral(" "))
        .toLower();
    return {
        {QStringLiteral("utr"), utr},
        {QStringLiteral("som"), som},
        {QStringLiteral("logic"), logic},
        {QStringLiteral("link"), link},
        {QStringLiteral("localizacao"), localizacao},
        {QStringLiteral("unidade"), unidade},
        {QStringLiteral("cota"), cota},
        {QStringLiteral("eixo"), eixo},
        {QStringLiteral("text"), text},
    };
}

QVariantMap makeCableRow(
    const QString& cor,
    const QString& pb,
    const QString& par,
    const QString& fio,
    const QString& anilha,
    const QString& corAnilha)
{
    const QString text = QStringList{cor, pb, par, fio, anilha, corAnilha}
        .join(QStringLiteral(" "))
        .toLower();
    QVariantMap row{
        {QStringLiteral("cor"), cor},
        {QStringLiteral("pb"), pb},
        {QStringLiteral("par"), par},
        {QStringLiteral("fio"), fio},
        {QStringLiteral("anilha"), anilha},
        {QStringLiteral("corAnilha"), corAnilha},
        {QStringLiteral("text"), text},
    };

    // A group row (Laranja/Violeta: pares "17-20", fios "51-59") stands for 9 conductors that repeat the
    // Rosa pattern of doc 6006-DC-7199-E. They go in "children"; the table shows them when the row is
    // expanded. The conductor rows have no range, so this does not recurse further.
    static const char* const pattern[9][2] = {
        {"Azul", "Preto"}, {"Vermelho", "Branco"}, {"Cinza", "Preto"}, {"Amarelo", "Branco"}, {"Verde", "Preto"},
        {"Marrom", "Branco"}, {"Preto", "Preto"}, {"Branco", "Branco"}, {"Ciano", "-"},
    };
    const QStringList pares = par.split(QLatin1Char('-'));
    const QStringList fios = fio.split(QLatin1Char('-'));
    bool parOk = false;
    bool fioOk = false;
    const int firstPar = pares.first().toInt(&parOk);
    const int firstFio = fios.first().toInt(&fioOk);
    if (pares.size() == 2 && fios.size() == 2 && parOk && fioOk) {
        QVariantList children;
        for (int i = 0; i < 9; ++i) {
            QVariantMap child = makeCableRow(
                QLatin1String(pattern[i][0]),
                QLatin1String(pattern[i][1]),
                i < 8 ? QString::number(firstPar + (i / 2)) : QStringLiteral("-"),
                QStringLiteral("%1").arg(firstFio + i, 2, 10, QLatin1Char('0')),
                anilha,
                corAnilha);
            child.insert(QStringLiteral("child"), true);
            children.append(child);
        }
        row.insert(QStringLiteral("children"), children);
    }
    return row;
}

// Row keys are the CSV column names of data/rtu_channel_rows.csv.
const QStringList& channelColumns()
{
    static const QStringList columns{
        QStringLiteral("utr"),
        QStringLiteral("logic"),
        QStringLiteral("canal"),
        QStringLiteral("canal_alternativo"),
        QStringLiteral("endereco"),
        QStringLiteral("protocolo"),
        QStringLiteral("tipo_canal"),
        QStringLiteral("baud"),
        QStringLiteral("ip"),
        QStringLiteral("porta"),
    };
    return columns;
}

QVariantMap makeChannelRow(const QStringList& fields)
{
    const QStringList& columns = channelColumns();
    Q_ASSERT(fields.size() == columns.size());
    QVariantMap row{{QStringLiteral("text"), fields.join(QStringLiteral(" ")).toLower()}};
    for (qsizetype i = 0; i < columns.size(); ++i) {
        row.insert(columns.at(i), fields.at(i));
    }
    return row;
}

QStringList splitCsvLine(const QString& line)
{
    QStringList fields;
    QString field;
    bool quoted = false;
    for (qsizetype i = 0; i < line.size(); ++i) {
        const QChar ch = line.at(i);
        if (ch == QLatin1Char('"')) {
            if (quoted && i + 1 < line.size() && line.at(i + 1) == QLatin1Char('"')) {
                field.append(ch);
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (ch == QLatin1Char(',') && !quoted) {
            fields.append(field.trimmed());
            field.clear();
        } else {
            field.append(ch);
        }
    }
    fields.append(field.trimmed());
    return fields;
}

bool validateHeader(const QStringList& actual, const QStringList& expected)
{
    if (actual.size() != expected.size()) {
        return false;
    }
    for (qsizetype i = 0; i < actual.size(); ++i) {
        if (actual.at(i) != expected.at(i)) {
            return false;
        }
    }
    return true;
}

QVariantList rowsFromCsv(
    const QString& filePath,
    const QStringList& expectedHeader,
    const std::function<QVariantMap(const QStringList&)>& makeRow,
    QString* error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error != nullptr) {
            *error = file.errorString();
        }
        return {};
    }

    QTextStream stream(&file);
    if (stream.atEnd()) {
        if (error != nullptr) {
            *error = QStringLiteral("CSV vazio");
        }
        return {};
    }

    const QStringList header = splitCsvLine(stream.readLine());
    if (!validateHeader(header, expectedHeader)) {
        if (error != nullptr) {
            *error = QStringLiteral("Cabecalho CSV invalido");
        }
        return {};
    }

    QVariantList rows;
    int lineNumber = 1;
    while (!stream.atEnd()) {
        ++lineNumber;
        const QString line = stream.readLine();
        if (line.trimmed().isEmpty()) {
            continue;
        }
        const QStringList fields = splitCsvLine(line);
        if (fields.size() != expectedHeader.size()) {
            if (error != nullptr) {
                *error = QStringLiteral("Linha CSV invalida: %1").arg(lineNumber);
            }
            return {};
        }
        rows.append(makeRow(fields));
    }

    if (rows.isEmpty() && error != nullptr) {
        *error = QStringLiteral("CSV sem dados");
    }
    return rows;
}

} // namespace

QVariantList TableData::rtuRows()
{
    return {
        makeRtuRow("UTR501", "A01R01", "1", "1", "Casa de Forca", "U01", "108", "C-D"),
        makeRtuRow("UTR502", "A02R01", "2", "2", "Casa de Forca", "U02", "108", "C-D"),
        makeRtuRow("UTR503", "A03R01", "3", "3", "Casa de Forca", "U03", "108", "C-D"),
        makeRtuRow("UTR504", "A04R01", "4", "4", "Casa de Forca", "U04", "108", "C-D"),
        makeRtuRow("UTR505", "A05R01", "5", "5", "Casa de Forca", "U05", "108", "C-D"),
        makeRtuRow("UTR506", "A06R01", "6", "1", "Casa de Forca", "U06", "108", "C-D"),
        makeRtuRow("UTR507", "A07R01", "7", "7", "Casa de Forca", "U07", "108", "C-D"),
        makeRtuRow("UTR508", "A08R01", "8", "8", "Casa de Forca", "U08", "108", "C-D"),
        makeRtuRow("UTR509", "A09R01", "9", "9", "Casa de Forca", "U09", "108", "C-D"),
        makeRtuRow("UTR610", "B10R01", "10", "10", "Casa de Forca", "U10", "108", "C-D"),
        makeRtuRow("UTR611", "B11R01", "11", "11", "Casa de Forca", "U11", "108", "C-D"),
        makeRtuRow("UTR612", "B12R01", "12", "12", "Casa de Forca", "U12", "108", "C-D"),
        makeRtuRow("UTR613", "B13R01", "13", "13", "Casa de Forca", "U13", "108", "C-D"),
        makeRtuRow("UTR614", "B14R01", "14", "14", "Casa de Forca", "U14", "108", "C-D"),
        makeRtuRow("UTR615", "B15R01", "15", "15", "Casa de Forca", "U15", "108", "C-D"),
        makeRtuRow("UTR616", "B16R01", "16", "16", "Casa de Forca", "U16", "108", "C-D"),
        makeRtuRow("UTR617", "B17R01", "17", "17", "Casa de Forca", "U17", "108", "C-D"),
        makeRtuRow("UTR618", "B18R01", "18", "18", "Casa de Forca", "U18", "108", "C-D"),
        makeRtuRow("UTR520", "C45A01", "20", "19", "GIS", "U02", "124", "A-B"),
        makeRtuRow("UTR520-1", "C45A02", "21", "20", "GIS", "U03", "124", "A-B"),
        makeRtuRow("UTR521", "C45A03", "22", "21", "GIS", "U05", "124", "A-B"),
        makeRtuRow("UTR522", "C45A04", "23", "22", "GIS", "U08", "124", "A-B"),
        makeRtuRow("UTR620", "D45A01", "24", "23", "GIS", "U12", "124", "A-B"),
        makeRtuRow("UTR621", "D45A02", "25", "24", "GIS", "U14", "124", "A-B"),
        makeRtuRow("UTR622", "D45A03", "26", "25", "GIS", "U16", "124", "A-B"),
        makeRtuRow("UTR622-1", "D45A04", "27", "26", "GIS", "U17", "124", "A-B"),
        makeRtuRow("UTR530", "J61A01", "30", "27", "Casa de Forca", "U3", "115", "C-D"),
        makeRtuRow("UTR531", "J61A02", "31", "28", "Casa de Forca", "U8", "115", "C-D"),
        makeRtuRow("UTR532", "J61A03", "32", "29", "Casa de Forca", "AMD2", "127,6", "C-D"),
        makeRtuRow("UTR533", "J61A04", "33", "30", "Casa de Forca", "AMD3", "144,5", "A-B"),
        makeRtuRow("UTR534", "J61A05", "34", "31", "Casa de Forca", "U7", "127,6", "C-D"),
        makeRtuRow("UTR534-1", "J61A06", "35", "32", "GIS", "U9A", "132", "A-B"),
        makeRtuRow("UTR630", "K61A01", "36", "33", "Casa de Forca", "U12", "115", "C-D"),
        makeRtuRow("UTR631", "K61A02", "37", "34", "Casa de Forca", "AMC2", "127,6", "C-D"),
        makeRtuRow("UTR632", "K61A03", "38", "35", "Casa de Forca", "U16", "115", "C-D"),
        makeRtuRow("UTR633", "K61A04", "39", "36", "Casa de Forca", "AMC1", "144,5", "A-B"),
        makeRtuRow("UTR634", "K61A05", "40", "37", "Casa de Forca", "U15", "115", "C-D"),
        makeRtuRow("UTR540", "J61A07", "41", "38", "Barragem", "U3", "214", ""),
        makeRtuRow("UTR541", "J61A08", "42", "39", "Barragem", "U9", "144,5", ""),
        makeRtuRow("UTR640", "K61A06", "43", "40", "Barragem", "U13", "214", ""),
        makeRtuRow("UTR641", "K61A07", "44", "41", "Barragem", "U16", "214", ""),
        makeRtuRow("UTR501-1", "A01R02", "51", "43", "Casa de Forca", "U01", "98", "A-B"),
        makeRtuRow("UTR502-1", "A02R02", "52", "44", "Casa de Forca", "U02", "98", "A-B"),
        makeRtuRow("UTR503-1", "A03R02", "53", "45", "Casa de Forca", "U03", "98", "A-B"),
        makeRtuRow("UTR504-1", "A04R02", "54", "46", "Casa de Forca", "U04", "98", "A-B"),
        makeRtuRow("UTR505-1", "A05R02", "55", "47", "Casa de Forca", "U05", "98", "A-B"),
        makeRtuRow("UTR506-1", "A06R02", "56", "48", "Casa de Forca", "U06", "98", "A-B"),
        makeRtuRow("UTR507-1", "A07R02", "57", "49", "Casa de Forca", "U07", "98", "A-B"),
        makeRtuRow("UTR508-1", "A08R02", "58", "50", "Casa de Forca", "U08", "98", "A-B"),
        makeRtuRow("UTR509-1", "A09R02", "59", "51", "Casa de Forca", "U09", "98", "A-B"),
        makeRtuRow("UTR610-1", "B10R02", "60", "52", "Casa de Forca", "U10", "98", "A-B"),
        makeRtuRow("UTR611-1", "B11R02", "61", "53", "Casa de Forca", "U11", "98", "A-B"),
        makeRtuRow("UTR612-1", "B12R02", "62", "54", "Casa de Forca", "U12", "98", "A-B"),
        makeRtuRow("UTR613-1", "B13R02", "63", "55", "Casa de Forca", "U13", "98", "A-B"),
        makeRtuRow("UTR614-1", "B14R02", "64", "56", "Casa de Forca", "U14", "98", "A-B"),
        makeRtuRow("UTR615-1", "B15R02", "65", "57", "Casa de Forca", "U15", "98", "A-B"),
        makeRtuRow("UTR616-1", "B16R02", "66", "58", "Casa de Forca", "U16", "98", "A-B"),
        makeRtuRow("UTR617-1", "B17R02", "67", "59", "Casa de Forca", "U17", "98", "A-B"),
        makeRtuRow("UTR618-1", "B18R02", "68", "60", "Casa de Forca", "U18", "98", "A-B"),
        makeRtuRow("UTR550", "H20A01", "80", "62", "Vertedouro", "", "214", ""),
        makeRtuRow("UTR570-2", "T75A04", "81", "63", "Casa de Forca", "U10", "131", "C-D"),
        makeRtuRow("UTR670-1", "T75A05", "82", "64", "Casa de Forca", "U9A", "131", "C-D"),
        makeRtuRow("UTR570-1", "T75A03", "84", "70", "Casa de Forca", "U9A", "131", "C-D"),
        makeRtuRow("UTR670-2", "T75A06", "87", "71", "Casa de Forca", "U10", "131", "C-D"),
        // Not in the location documents: only Logic and Link come from the SCADA database.
        makeRtuRow("SEMD1", "-", "102", "68", "-", "-", "-", "-"),
        makeRtuRow("SEMD3", "-", "105", "72", "-", "-", "-", "-"),
    };
}

QVariantList TableData::cableRows()
{
    return {
        makeCableRow("Azul", "Preto", "1", "11", "I", "Rosa"),
        makeCableRow("Vermelho", "Branco", "1", "12", "I", "Rosa"),
        makeCableRow("Cinza", "Preto", "2", "13", "I", "Rosa"),
        makeCableRow("Amarelo", "Branco", "2", "14", "I", "Rosa"),
        makeCableRow("Verde", "Preto", "3", "15", "I", "Rosa"),
        makeCableRow("Marrom", "Branco", "3", "16", "I", "Rosa"),
        makeCableRow("Preto", "Preto", "4", "17", "I", "Rosa"),
        makeCableRow("Branco", "Branco", "4", "18", "I", "Rosa"),
        makeCableRow("Ciano", "-", "-", "19", "I", "Rosa"),
        makeCableRow("Azul", "Preto", "5", "21", "II", "Rosa"),
        makeCableRow("Vermelho", "Branco", "5", "22", "II", "Rosa"),
        makeCableRow("Cinza", "Preto", "6", "23", "II", "Rosa"),
        makeCableRow("Amarelo", "Branco", "6", "24", "II", "Rosa"),
        makeCableRow("Verde", "Preto", "7", "25", "II", "Rosa"),
        makeCableRow("Marrom", "Branco", "7", "26", "II", "Rosa"),
        makeCableRow("Preto", "Preto", "8", "27", "II", "Rosa"),
        makeCableRow("Branco", "Branco", "8", "28", "II", "Rosa"),
        makeCableRow("Ciano", "-", "-", "29", "II", "Rosa"),
        makeCableRow("Azul", "Preto", "9", "31", "III", "Rosa"),
        makeCableRow("Vermelho", "Branco", "9", "32", "III", "Rosa"),
        makeCableRow("Cinza", "Preto", "10", "33", "III", "Rosa"),
        makeCableRow("Amarelo", "Branco", "10", "34", "III", "Rosa"),
        makeCableRow("Verde", "Preto", "11", "35", "III", "Rosa"),
        makeCableRow("Marrom", "Branco", "11", "36", "III", "Rosa"),
        makeCableRow("Preto", "Preto", "12", "37", "III", "Rosa"),
        makeCableRow("Branco", "Branco", "12", "38", "III", "Rosa"),
        makeCableRow("Ciano", "-", "-", "39", "III", "Rosa"),
        makeCableRow("Azul", "Preto", "13", "41", "IV", "Rosa"),
        makeCableRow("Vermelho", "Branco", "13", "42", "IV", "Rosa"),
        makeCableRow("Cinza", "Preto", "14", "43", "IV", "Rosa"),
        makeCableRow("Amarelo", "Branco", "14", "44", "IV", "Rosa"),
        makeCableRow("Verde", "Preto", "15", "45", "IV", "Rosa"),
        makeCableRow("Marrom", "Branco", "15", "46", "IV", "Rosa"),
        makeCableRow("Preto", "Preto", "16", "47", "IV", "Rosa"),
        makeCableRow("Branco", "Branco", "16", "48", "IV", "Rosa"),
        makeCableRow("Ciano", "-", "-", "49", "IV", "Rosa"),
        makeCableRow("-", "-", "17-20", "51-59", "I", "Laranja"),
        makeCableRow("-", "-", "21-24", "61-69", "II", "Laranja"),
        makeCableRow("-", "-", "25-28", "71-79", "III", "Laranja"),
        makeCableRow("-", "-", "29-32", "81-89", "IV", "Laranja"),
        makeCableRow("-", "-", "33-36", "91-99", "I", "Violeta"),
        makeCableRow("-", "-", "37-40", "01-09", "II", "Violeta"),
    };
}

QVariantList TableData::channelRows()
{
    return {
        makeChannelRow({"UTR501", "1", "1", "129", "1", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR502", "2", "2", "130", "2", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR503", "3", "3", "131", "3", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR504", "4", "4", "132", "4", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR505", "5", "5", "133", "5", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR506", "6", "73", "201", "1", "IEC 60870-5-104", "TCP", "", "172.31.93.14", "2404"}),
        makeChannelRow({"UTR507", "7", "7", "135", "7", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR508", "8", "8", "136", "8", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR509", "9", "9", "137", "9", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR610", "10", "10", "138", "10", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR611", "11", "11", "139", "11", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR612", "12", "12", "140", "12", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR613", "13", "13", "141", "13", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR614", "14", "14", "142", "14", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR615", "15", "15", "143", "15", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR616", "16", "16", "144", "16", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR617", "17", "17", "145", "17", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR618", "18", "18", "146", "18", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR520", "20", "19", "147", "19", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR520-1", "21", "20", "148", "20", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR521", "22", "21", "149", "21", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR522", "23", "22", "150", "22", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR620", "24", "23", "151", "23", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR621", "25", "24", "152", "24", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR622", "26", "25", "153", "25", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR622-1", "27", "26", "154", "26", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR530", "30", "27", "155", "27", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR531", "31", "28", "156", "28", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR532", "32", "29", "157", "29", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR533", "33", "30", "158", "30", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR534", "34", "31", "159", "31", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR534-1", "35", "36", "164", "32", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR630", "36", "37", "165", "33", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR631", "37", "38", "166", "34", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR632", "38", "39", "167", "35", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR633", "39", "40", "168", "36", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR634", "40", "41", "169", "37", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR540", "41", "42", "170", "38", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR541", "42", "43", "171", "39", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR640", "43", "44", "172", "40", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR641", "44", "45", "173", "41", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR501-1", "51", "46", "174", "43", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR502-1", "52", "47", "175", "44", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR503-1", "53", "48", "176", "45", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR504-1", "54", "49", "177", "46", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR505-1", "55", "50", "178", "47", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR506-1", "56", "74", "202", "1", "IEC 60870-5-104", "TCP", "", "172.31.93.56", "2404"}),
        makeChannelRow({"UTR507-1", "57", "52", "180", "49", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR508-1", "58", "53", "181", "50", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR509-1", "59", "54", "182", "51", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR610-1", "60", "55", "183", "52", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR611-1", "61", "56", "184", "53", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR612-1", "62", "57", "185", "54", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR613-1", "63", "58", "186", "55", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR614-1", "64", "59", "187", "56", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR615-1", "65", "60", "188", "57", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR616-1", "66", "61", "189", "58", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR617-1", "67", "62", "190", "59", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR618-1", "68", "63", "191", "60", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR550", "80", "64", "192", "62", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR570-2", "81", "65", "193", "63", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR670-1", "82", "66", "194", "64", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR570-1", "84", "34", "162", "70", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"UTR670-2", "87", "35", "163", "71", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"SEMD1", "102", "67", "195", "68", "IEC 60870-5-101", "PCI", "19200", "", ""}),
        makeChannelRow({"SEMD3", "105", "71", "199", "72", "IEC 60870-5-101", "PCI", "19200", "", ""}),
    };
}

QVariantList TableData::rtuRowsFromCsv(const QString& filePath, QString* error)
{
    static const QStringList expectedHeader{
        QStringLiteral("utr"),
        QStringLiteral("som"),
        QStringLiteral("logic"),
        QStringLiteral("link"),
        QStringLiteral("localizacao"),
        QStringLiteral("unidade"),
        QStringLiteral("cota"),
        QStringLiteral("eixo"),
    };
    return rowsFromCsv(filePath, expectedHeader, [](const QStringList& fields) {
        return makeRtuRow(
            fields.at(0),
            fields.at(1),
            fields.at(2),
            fields.at(3),
            fields.at(4),
            fields.at(5),
            fields.at(6),
            fields.at(7));
    }, error);
}

QVariantList TableData::cableRowsFromCsv(const QString& filePath, QString* error)
{
    static const QStringList expectedHeader{
        QStringLiteral("cor"),
        QStringLiteral("pb"),
        QStringLiteral("par"),
        QStringLiteral("fio"),
        QStringLiteral("anilha"),
        QStringLiteral("corAnilha"),
    };
    return rowsFromCsv(filePath, expectedHeader, [](const QStringList& fields) {
        return makeCableRow(
            fields.at(0),
            fields.at(1),
            fields.at(2),
            fields.at(3),
            fields.at(4),
            fields.at(5));
    }, error);
}

QVariantList TableData::channelRowsFromCsv(const QString& filePath, QString* error)
{
    return rowsFromCsv(filePath, channelColumns(), makeChannelRow, error);
}

QVariantList TableData::expandedRows(const QVariantList& rows, const QVariantMap& openGroups)
{
    QVariantList shown;
    for (const QVariant& value : rows) {
        shown.append(value);
        const QVariantMap row = value.toMap();
        if (openGroups.value(row.value(QStringLiteral("text")).toString()).toBool()) {
            shown.append(row.value(QStringLiteral("children")).toList());
        }
    }
    return shown;
}

QString TableData::searchKey(const QString& text)
{
    // NFD splits "c" + cedilla, "a" + tilde...; dropping the combining marks leaves the base letters.
    QString folded = text.normalized(QString::NormalizationForm_D);
    folded.removeIf([](QChar ch) { return ch.category() == QChar::Mark_NonSpacing; });
    return folded.toLower();
}

QVariantList TableData::filteredRows(const QVariantList& rows, const QString& search)
{
    const QString needle = searchKey(search.trimmed());
    if (needle.isEmpty()) {
        return rows;
    }
    const auto hasText = [&needle](const QVariant& value) {
        return searchKey(value.toMap().value(QStringLiteral("text")).toString()).contains(needle);
    };
    QVariantList filtered;
    for (const QVariant& value : rows) {
        const QVariantList children = value.toMap().value(QStringLiteral("children")).toList();
        if (hasText(value) || std::any_of(children.cbegin(), children.cend(), hasText)) {
            filtered.append(value);
        }
    }
    return filtered;
}

QString TableData::rowsText(const QVariantList& rows, const QStringList& keys, const QStringList& headers)
{
    static const QRegularExpression breaks(QStringLiteral("\r\n|[\t\r\n]"));
    const auto line = [](QStringList cells) {
        return cells.replaceInStrings(breaks, QStringLiteral(" ")).join(QLatin1Char('\t'));
    };
    QStringList lines;
    if (!headers.isEmpty()) {
        lines.append(line(headers));
    }
    for (const QVariant& value : rows) {
        const QVariantMap row = value.toMap();
        QStringList cells;
        for (const QString& key : keys) {
            cells.append(row.value(key).toString());
        }
        lines.append(line(cells));
    }
    return lines.join(QLatin1Char('\n'));
}

TableData::CellKind TableData::cellKind(const QString& value)
{
    static const QRegularExpression code(
        QRegularExpression::anchoredPattern(QStringLiteral("[0-9]+-[0-9]+|0x[0-9a-fA-F]+|[0-9]+(?:\\.[0-9]+){3}")));
    static const QRegularExpression number(QRegularExpression::anchoredPattern(
        QStringLiteral("[+-]?(?:[0-9]+[.,]?[0-9]*|[.,][0-9]+)(?:e[+-]?[0-9]+)?")));
    const QString text = value.trimmed();
    if (text.isEmpty() || text == QStringLiteral("-") || text == QStringLiteral("--")) {
        return EmptyCell;
    }
    if (code.match(text).hasMatch()) {
        return CodeCell;
    }
    return number.match(text).hasMatch() ? NumberCell : TextCell;
}

QVariantList TableData::columnAlignments(const QVariantList& rows, const QStringList& keys)
{
    QList<CellKind> kinds(keys.size(), EmptyCell);
    const std::function<void(const QVariantList&)> scan = [&](const QVariantList& list) {
        for (const QVariant& value : list) {
            const QVariantMap row = value.toMap();
            for (qsizetype i = 0; i < keys.size(); ++i) {
                kinds[i] = std::max(kinds[i], cellKind(row.value(keys[i]).toString()));
            }
            scan(row.value(QStringLiteral("children")).toList());
        }
    };
    scan(rows);
    QVariantList alignments;
    for (const CellKind kind : kinds) {
        alignments.append(int(kind == NumberCell ? Qt::AlignRight : kind == CodeCell ? Qt::AlignHCenter : Qt::AlignLeft));
    }
    return alignments;
}
