#pragma once
#include <QByteArray>
#include <QList>

// Incremental parser for Server-Sent Events. Feed it raw bytes as they arrive; it returns the
// `data:` payloads of every event completed so far. Handles events split across network reads,
// CRLF line endings and multi-line data fields.
class SseParser
{
public:
    QList<QByteArray> feed(const QByteArray &chunk);
    void reset() { m_buffer.clear(); m_data.clear(); }

private:
    QByteArray m_buffer;
    QByteArray m_data;
    bool m_hasData = false;
};
