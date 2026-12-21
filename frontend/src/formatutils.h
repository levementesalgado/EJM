#ifndef FORMATUTILS_H
#define FORMATUTILS_H

#include <QString>
#include <QDate>

inline QString formatSnakeCase(const QString &str)
{
    if (str.isEmpty()) return str;
    QString result = str;
    result.replace('_', ' ');
    result[0] = result[0].toUpper();
    for (int i = 1; i < result.size(); i++) {
        if (result[i - 1] == ' ')
            result[i] = result[i].toUpper();
    }
    return result;
}

inline QString formatarData(const QString &iso)
{
    if (iso.isEmpty()) return QString();
    const QDate data = QDate::fromString(iso.left(10), Qt::ISODate);
    return data.isValid() ? data.toString("dd/MM/yyyy") : iso;
}

inline QString formatarMoeda(double valor)
{
    const bool negativo = valor < 0;
    const double abs = negativo ? -valor : valor;

    QString numero = QString::number(abs, 'f', 2);
    const int ponto = numero.indexOf('.');
    QString inteiro = numero.left(ponto);
    const QString decimais = numero.mid(ponto + 1);

    for (int i = inteiro.size() - 3; i > 0; i -= 3)
        inteiro.insert(i, '.');

    return QString("%1R$ %2,%3").arg(negativo ? "-" : "").arg(inteiro, decimais);
}

/// Forma compacta para KPIs e cartões: "R$ 1,2 mi", "R$ 350,0 mil".
inline QString formatarMoedaCompacta(double valor)
{
    const bool negativo = valor < 0;
    const double abs = negativo ? -valor : valor;

    auto compacto = [negativo](double v, const QString &sufixo) {
        const QString numero = QString::number(v, 'f', v >= 100 ? 0 : 1).replace('.', ',');
        return QString("%1R$ %2 %3").arg(negativo ? "-" : "").arg(numero, sufixo);
    };

    if (abs >= 1e9) return compacto(abs / 1e9, "bi");
    if (abs >= 1e6) return compacto(abs / 1e6, "mi");
    if (abs >= 1e3) return compacto(abs / 1e3, "mil");
    return formatarMoeda(valor);
}

#endif // FORMATUTILS_H
