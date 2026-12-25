#include "Trust.h"
#include <QCryptographicHash>

QByteArray Trust::fingerprint(const QSslCertificate &cert)
{
    return cert.isNull() ? QByteArray() : cert.digest(QCryptographicHash::Sha256);
}

QString Trust::display(const QByteArray &fingerprint)
{
    return QString::fromLatin1(fingerprint.toHex(':')).toUpper();
}

bool Trust::accepts(const QSslCertificate &cert, const QList<QSslError> &errors) const
{
    if (cert.isNull())
        return false;
    return pin.isEmpty() ? errors.isEmpty() : fingerprint(cert) == pin;
}
