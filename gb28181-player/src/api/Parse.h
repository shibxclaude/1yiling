#pragma once
#include "Types.h"
#include <QByteArray>

/// 平台接口返回内容的解析。格式不对时返回 false，不改动输出。
namespace parse {
bool tree(const QByteArray &json, QVector<Device> *out);
bool play(const QByteArray &json, PlayInfo *out);
bool records(const QByteArray &json, QVector<RecordItem> *out, bool *complete);
/// 给用户看的错误说明；优先使用平台返回的 message。
QString error(int status, const QByteArray &body);
}
