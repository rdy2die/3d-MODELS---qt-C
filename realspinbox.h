#ifndef REALSPINBOX_H
#define REALSPINBOX_H

#include <QtGlobal>
#include <QDoubleSpinBox>
#include <QValidator>
#include <QString>
#include <QLocale>
#include <QChar>

class RealSpinBox : public QDoubleSpinBox
{
public:
    explicit RealSpinBox(QWidget *parent = nullptr)
        : QDoubleSpinBox(parent)
    {
        setDecimals(12);
        setRange(-1.0e300, 1.0e300);
        setKeyboardTracking(false);
    }

protected:
    QValidator::State validate(QString &input, int &pos) const override
    {
        Q_UNUSED(pos);
        if (input.isEmpty())
            return QValidator::Intermediate;
        const QString t = normalized(input);
        if (t == QLatin1String("-") || t == QLatin1String("+") ||
            t == QLatin1String(".") || t == QLatin1String("-.") ||
            t == QLatin1String("+.") ||
            t.endsWith(QLatin1Char('e')) || t.endsWith(QLatin1Char('E')) ||
            t.endsWith(QLatin1String("e-")) || t.endsWith(QLatin1String("e+")) ||
            t.endsWith(QLatin1String("E-")) || t.endsWith(QLatin1String("E+")))
            return QValidator::Intermediate;
        bool ok = false;
        t.toDouble(&ok);
        return ok ? QValidator::Acceptable : QValidator::Invalid;
    }

    double valueFromText(const QString &text) const override
    {
        bool ok = false;
        const double v = normalized(text).toDouble(&ok);
        return ok ? v : 0.0;
    }

    QString textFromValue(double value) const override
    {
        QLocale loc = locale();
        loc.setNumberOptions(QLocale::OmitGroupSeparator);
        return loc.toString(value, 'g', 12);
    }

private:
    static QString normalized(const QString &s)
    {
        QString t = s;
        t.remove(QLatin1Char(' '));
        t.remove(QChar(0x00A0));
        t.replace(QLatin1Char(','), QLatin1Char('.'));
        return t;
    }
};

#endif
