#ifndef FORMATUTILS_H
#define FORMATUTILS_H

#include <QString>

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

#endif // FORMATUTILS_H
