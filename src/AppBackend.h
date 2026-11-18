#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

struct PointResult;
enum class AnalogInputMode;

class AppBackend final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString analogModeMeasured READ analogModeMeasured CONSTANT)
    // Linux display warning (DisplayMode::Warning::toMap), empty when there is none; set by main.cpp before load.
    Q_PROPERTY(QVariantMap displayWarning MEMBER displayWarning_ NOTIFY displayWarningChanged)

public:
    explicit AppBackend(QObject* parent = nullptr);

    [[nodiscard]] QString analogModeMeasured() const;

    Q_INVOKABLE QVariantList analogModeOptions() const;
    Q_INVOKABLE QVariantMap bitbyteFromPtno(const QString& value) const;
    Q_INVOKABLE QVariantMap ptnoFromBitbyte(const QString& value) const;
    Q_INVOKABLE QVariantMap calculateAnalog(
        const QString& limInf,
        const QString& limSup,
        const QString& rangeInf,
        const QString& rangeSup,
        const QString& value,
        const QString& inputMode) const;
    // Calculator v2: transducer "0-20"/"4-20"/"outro" (typed limits), polarity "unipolar"/"bipolar"; edited is
    // "bias_scale" while BIAS or SCALE is typed (the range follows them), anything else keeps the range and
    // derives BIAS/SCALE. Returns every field, so the others follow the edited one.
    Q_INVOKABLE QVariantMap analogUpdate(
        const QString& transducer,
        const QString& polarity,
        const QString& limInf,
        const QString& limSup,
        const QString& rangeInf,
        const QString& rangeSup,
        const QString& bias,
        const QString& scale,
        const QString& edited,
        const QString& valueMode,
        const QString& value) const;
    // Transducer for typed limits: "4-20", "0-20" (or -20..20 bipolar), else "outro".
    Q_INVOKABLE QString transducerFor(const QString& limInf, const QString& limSup, const QString& polarity) const;
    // Theme chosen in Configuracoes > Tema, kept in QSettings ("gruvbox" until one is chosen).
    Q_INVOKABLE QString savedTheme() const;
    Q_INVOKABLE void saveTheme(const QString& name) const;
    // Guia NMR5 (Ajuda > Guia NMR5): guia.html from the resources; its images are under qrc:/guia/img/.
    Q_INVOKABLE QString guideHtml() const;

signals:
    void displayWarningChanged();

private:
    QVariantMap displayWarning_;
    [[nodiscard]] static QVariantMap makeError(const QString& message);
    [[nodiscard]] static QVariantMap pointResultMap(const PointResult& result);
};
