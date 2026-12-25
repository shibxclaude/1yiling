#pragma once
#include <QByteArray>
#include <QList>
#include <QSslCertificate>
#include <QSslError>
#include <QString>

/// 服务器证书的信任规则，接口、推送、视频三种连接共用。
/// 保存过指纹时只认这张证书；没有保存过时要求证书能通过系统校验。
struct Trust {
    QByteArray pin; ///< SHA-256，原始 32 字节；空表示没有保存过

    static QByteArray fingerprint(const QSslCertificate &cert);
    static QString display(const QByteArray &fingerprint);
    bool accepts(const QSslCertificate &cert, const QList<QSslError> &errors) const;
};
