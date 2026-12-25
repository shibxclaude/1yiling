#pragma once
#include <QString>
#include <QVector>

struct CruiseGroup {
    QString name;
    QVector<qint64> channels;
};

/// 轮巡组保存在本机的一个 JSON 文件里。
class GroupStore {
public:
    explicit GroupStore(QString file);
    QVector<CruiseGroup> load() const; ///< 文件不存在或损坏时返回空
    bool save(const QVector<CruiseGroup> &groups) const;

private:
    QString m_file;
};
