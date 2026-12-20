#pragma once
#include <QList>
#include <QString>

struct Scene {
    QString heading;   // e.g. "INT. KITCHEN - NIGHT"
    QString body;      // action and dialogue under the heading
    int startLine = 0; // 0-based line of the heading in the source text
};

// Splits screenplay text (Fountain-style) into scenes at INT./EXT./INT/EXT./I/E. headings,
// or at forced headings that start with a single '.'.
QList<Scene> parseScenes(const QString &text);
