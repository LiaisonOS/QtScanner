//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : ScannerEngine — implementation.
//

#include "ScannerEngine.h"
#include <QDebug>

ScannerEngine::ScannerEngine(FrequencyList *list, QObject *parent)
    : QObject(parent)
    , m_list(list)
{
    m_dwellTimer = new QTimer(this);
    m_dwellTimer->setInterval(1000);   // 1s ticks
    connect(m_dwellTimer, &QTimer::timeout, this, &ScannerEngine::onDwellTick);

    m_sqlTimer = new QTimer(this);
    m_sqlTimer->setInterval(300);      // 300ms SQL poll
    connect(m_sqlTimer, &QTimer::timeout, this, &ScannerEngine::onSqlPoll);

    m_sock = new QTcpSocket(this);
    connect(m_sock, &QTcpSocket::connected,
            this, &ScannerEngine::onRigctldConnected);
    connect(m_sock, &QTcpSocket::disconnected,
            this, &ScannerEngine::onRigctldDisconnected);
    connect(m_sock, &QTcpSocket::errorOccurred,
            this, &ScannerEngine::onRigctldError);

    // Persistent connection to rigctld. If it fails (rigctld not up),
    // we'll retry on start().
    m_sock->connectToHost("127.0.0.1", 4532);
}

void ScannerEngine::setState(State s)
{
    if (m_state == s) return;
    m_state = s;
    emit stateChanged(s);
}

void ScannerEngine::onRigctldConnected()
{
    m_rigctldStatus = "connected";
    emit rigctldStatusChanged(m_rigctldStatus);
}

void ScannerEngine::onRigctldDisconnected()
{
    m_rigctldStatus = "disconnected";
    emit rigctldStatusChanged(m_rigctldStatus);
    // If we were running, stop — we can't scan without rigctld.
    if (m_state != State::Stopped) stop();
}

void ScannerEngine::onRigctldError()
{
    m_rigctldStatus = "error: " + m_sock->errorString();
    emit rigctldStatusChanged(m_rigctldStatus);
}

QString ScannerEngine::rigctldQuery(const QString &cmd, int timeoutMs)
{
    if (m_sock->state() != QTcpSocket::ConnectedState) return QString();
    // Discard any pending unread data from a previous request
    m_sock->readAll();
    QByteArray payload = cmd.toUtf8();
    if (!payload.endsWith('\n')) payload.append('\n');
    m_sock->write(payload);
    if (!m_sock->waitForBytesWritten(timeoutMs)) return QString();
    if (!m_sock->waitForReadyRead(timeoutMs))    return QString();
    QByteArray resp = m_sock->readAll();
    return QString::fromUtf8(resp).trimmed();
}

void ScannerEngine::tuneCurrent()
{
    if (m_index < 0 || m_index >= m_list->entries().size()) return;
    const auto &e = m_list->entries()[m_index];

    // Set frequency first
    QString rF = rigctldQuery(QString("F %1").arg(e.freqHz));
    if (!rF.startsWith("RPRT 0") && !rF.isEmpty())
        qDebug() << "rigctld F reply:" << rF;

    // Then mode+passband. Two-shot: if the user specified an explicit
    // passband and rigctld rejects it (many rigs — especially Yaesu —
    // only accept the exact FIR filter widths supported for THAT mode,
    // so `M LSB 2400` fails even though `M USB 2400` works because the
    // LSB IF filter has different width steps), retry with passband=0
    // which tells hamlib "leave filter alone, just change mode". The
    // mode change itself is the important part — filter is secondary.
    QString rM;
    if (e.bwHz > 0) {
        rM = rigctldQuery(QString("M %1 %2").arg(e.mode).arg(e.bwHz));
        if (!rM.startsWith("RPRT 0")) {
            qDebug() << "rigctld M" << e.mode << e.bwHz << "reply:" << rM
                     << "— retrying with passband=0";
            rM = rigctldQuery(QString("M %1 0").arg(e.mode));
        }
    } else {
        // Operator explicitly chose "default passband" — never specify one.
        rM = rigctldQuery(QString("M %1 0").arg(e.mode));
    }
    if (!rM.startsWith("RPRT 0") && !rM.isEmpty())
        qDebug() << "rigctld M reply:" << rM;
}

bool ScannerEngine::isCarrierPresent()
{
    // Hamlib's SQL level: 0.0 (open) to 1.0 (closed/no signal).
    // Some rigs return "get_dcd" as 0/1 via `l DCD` — that's the
    // direct "carrier detect" signal from the rig. Prefer DCD when
    // available; fall back to STRENGTH threshold if not.
    QString dcd = rigctldQuery("l DCD");
    if (!dcd.isEmpty() && !dcd.startsWith("RPRT -")) {
        // "1" = carrier present, "0" = no carrier
        return dcd == "1";
    }
    // Fallback: STRENGTH (dB relative to S9). >-54 dB is "S3 or better".
    // Not all rigs support DCD; STRENGTH is more widely implemented.
    QString s = rigctldQuery("l STRENGTH");
    bool ok = false;
    double dB = s.toDouble(&ok);
    if (ok) return dB > -54.0;
    return false;   // rig can't tell us — assume no carrier
}

bool ScannerEngine::hopToNextEnabled()
{
    const auto &list = m_list->entries();
    if (list.isEmpty()) return false;
    // Find next enabled starting after current index. Wrap. Cap loop
    // count at list.size()+1 to avoid infinite loop if all disabled.
    int start = m_index;
    for (int i = 0; i < list.size(); ++i) {
        m_index = (start + 1 + i) % list.size();
        if (list[m_index].enabled) {
            m_dwellRemaining = m_list->dwellSeconds();
            emit currentEntryChanged(m_index);
            emit remainingChanged(m_dwellRemaining);
            tuneCurrent();
            return true;
        }
    }
    // No enabled entries — fail-stop
    m_index = -1;
    emit currentEntryChanged(-1);
    return false;
}

void ScannerEngine::start()
{
    if (m_state != State::Stopped) return;
    if (m_sock->state() != QTcpSocket::ConnectedState) {
        // Try to reconnect once. If still not connected after 1s,
        // give up — UI will show the rigctld status.
        m_sock->connectToHost("127.0.0.1", 4532);
        m_sock->waitForConnected(1000);
    }
    if (m_sock->state() != QTcpSocket::ConnectedState) {
        m_rigctldStatus = "rigctld unreachable — start aborted";
        emit rigctldStatusChanged(m_rigctldStatus);
        return;
    }
    if (!hopToNextEnabled()) {
        m_rigctldStatus = "no enabled entries";
        emit rigctldStatusChanged(m_rigctldStatus);
        return;
    }
    setState(State::Dwelling);
    m_dwellTimer->start();
    m_sqlTimer->start();
}

void ScannerEngine::stop()
{
    m_dwellTimer->stop();
    m_sqlTimer->stop();
    m_dwellRemaining = 0;
    emit remainingChanged(0);
    setState(State::Stopped);
}

void ScannerEngine::togglePause()
{
    if (m_state == State::Stopped) start();
    else stop();
}

void ScannerEngine::skipCurrent()
{
    if (m_state == State::Stopped) return;
    // Immediately hop, regardless of dwell/hold state.
    if (hopToNextEnabled()) {
        setState(State::Dwelling);
        if (!m_dwellTimer->isActive()) m_dwellTimer->start();
        if (!m_sqlTimer->isActive())   m_sqlTimer->start();
    }
}

void ScannerEngine::releaseHold()
{
    if (m_state != State::Holding) return;
    // Exit hold, resume dwelling with whatever seconds remained.
    setState(State::Dwelling);
    if (!m_dwellTimer->isActive()) m_dwellTimer->start();
}

void ScannerEngine::onDwellTick()
{
    if (m_state != State::Dwelling) return;
    m_dwellRemaining--;
    emit remainingChanged(m_dwellRemaining);
    if (m_dwellRemaining <= 0) {
        if (!hopToNextEnabled()) stop();
    }
}

void ScannerEngine::onSqlPoll()
{
    if (m_state == State::Stopped) return;
    // Carrier-hold disabled (typical for HF where SQL is always open):
    // never enter Holding, just let the dwell timer run its full course.
    if (!m_list->carrierHoldEnabled()) {
        if (m_state == State::Holding) {
            // Safety net — if operator turned hold off while we're in
            // Hold, snap out of it so the scan resumes.
            setState(State::Dwelling);
            if (!m_dwellTimer->isActive()) m_dwellTimer->start();
        }
        return;
    }
    // Only meaningful during Dwelling — during Holding we're already
    // waiting for signal to drop, no need to poll.
    if (m_state == State::Dwelling) {
        if (isCarrierPresent()) {
            // Enter hold — pause dwell countdown but keep sql polling
            // so we notice when signal drops.
            m_dwellTimer->stop();
            setState(State::Holding);
        }
    } else if (m_state == State::Holding) {
        if (!isCarrierPresent()) {
            // Signal dropped — resume dwelling.
            setState(State::Dwelling);
            if (!m_dwellTimer->isActive()) m_dwellTimer->start();
        }
    }
}
