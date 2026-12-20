#include "scenemodel.h"

int SceneModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_scenes.size());
}

QVariant SceneModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_scenes.size())
        return {};
    const Scene &s = m_scenes.at(index.row());
    switch (role) {
    case HeadingRole: return s.heading;
    case BodyRole: return s.body;
    case StartLineRole: return s.startLine;
    default: return {};
    }
}

QHash<int, QByteArray> SceneModel::roleNames() const
{
    return {{HeadingRole, "heading"}, {BodyRole, "body"}, {StartLineRole, "startLine"}};
}

void SceneModel::setText(const QString &text)
{
    if (text == m_text)
        return;
    m_text = text;
    const int oldCount = int(m_scenes.size());
    beginResetModel();
    m_scenes = parseScenes(text);
    endResetModel();
    emit textChanged();
    if (oldCount != m_scenes.size())
        emit countChanged();
}

QString SceneModel::sceneText(int row) const
{
    if (row < 0 || row >= m_scenes.size())
        return {};
    const Scene &s = m_scenes.at(row);
    return s.heading + QStringLiteral("\n\n") + s.body;
}
