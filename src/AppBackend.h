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
    // Calculator v2: transducer "0-20"/"4-20", polarity "unipolar"/"bipolar" and the field group the user
    // edited ("range", "bias_scale" or "value"); returns every field, so the others follow the edited one.
    Q_INVOKABLE QVariantMap analogUpdate(
        const QString& transducer,
        const QString& polarity,
        const QString& rangeInf,
        const QString& rangeSup,
        const QString& bias,
        const QString& scale,
        const QString& edited,
        const QString& valueMode,
        const QString& value) const;
    // Theme chosen in Configuracoes > Tema, kept in QSettings ("gruvbox" until one is chosen).
    Q_INVOKABLE QString savedTheme() const;
    Q_INVOKABLE void saveTheme(const QString& name) const;

private:
    [[nodiscard]] static QVariantMap makeError(const QString& message);
    [[nodiscard]] static QVariantMap pointResultMap(const PointResult& result);
};
