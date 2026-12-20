#include "sceneparser.h"

#include <QRegularExpression>

static bool isHeading(const QString &line)
{
    static const QRegularExpression re(QStringLiteral("^(INT\\.?/EXT|INT|EXT|EST|I/E)[\\. ]"),
                                       QRegularExpression::CaseInsensitiveOption);
    const QString t = line.trimmed();
    if (t.startsWith(QLatin1Char('.')) && t.size() > 1 && t.at(1) != QLatin1Char('.'))
        return true; // forced heading
    return re.match(t).hasMatch();
}

QList<Scene> parseScenes(const QString &text)
{
    QList<Scene> scenes;
    const QStringList lines = text.split(QLatin1Char('\n'));
    QStringList body;
    auto flush = [&] {
        if (!scenes.isEmpty())
            scenes.last().body = body.join(QLatin1Char('\n')).trimmed();
        body.clear();
    };
    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        if (isHeading(line)) {
            flush();
            QString heading = line.trimmed();
            if (heading.startsWith(QLatin1Char('.')))
                heading.remove(0, 1);
            scenes.append({heading.toUpper(), QString(), i});
        } else if (!scenes.isEmpty()) {
            body << line;
        }
    }
    flush();
    return scenes;
}
