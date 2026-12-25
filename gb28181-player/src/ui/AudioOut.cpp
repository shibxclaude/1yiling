#include "AudioOut.h"
#include "player/Session.h"

void AudioOut::setSource(Session *session)
{
    if (session == m_source)
        return;
    if (m_source) {
        m_source->disconnect(this);
        m_source->setAudio(false);
    }
    m_out.reset();
    m_rate = 0;
    m_source = session;
    if (session) {
        connect(session, &Session::audio, this, &AudioOut::write);
        session->setAudio(true);
    }
}

void AudioOut::write(const QByteArray &pcm, int rate)
{
    if (rate != m_rate) {
        QAudioFormat f;
        f.setSampleRate(rate);
        f.setChannelCount(1);
        f.setSampleSize(16);
        f.setCodec("audio/pcm");
        f.setByteOrder(QAudioFormat::LittleEndian);
        f.setSampleType(QAudioFormat::SignedInt);
        m_out.reset(new QAudioOutput(f));
        m_out->setBufferSize(rate * 2 * 3 / 10); // 0.3 秒，写不下的丢弃，避免声音越来越落后
        m_device = m_out->start();
        m_rate = rate;
    }
    if (m_device && m_out->bytesFree() >= pcm.size())
        m_device->write(pcm);
}
