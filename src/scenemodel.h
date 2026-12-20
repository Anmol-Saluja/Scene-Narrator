#pragma once
#include <QAbstractListModel>

#include "sceneparser.h"

// List of scenes in the current script, re-parsed whenever the text changes.
class SceneModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles { HeadingRole = Qt::UserRole + 1, BodyRole, StartLineRole };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString text() const { return m_text; }
    void setText(const QString &text);

    Q_INVOKABLE QString sceneText(int row) const;

signals:
    void textChanged();
    void countChanged();

private:
    QString m_text;
    QList<Scene> m_scenes;
};
