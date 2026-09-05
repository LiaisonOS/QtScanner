//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : Scan state machine + rigctld client.
//
//           States:
//             Stopped    — nothing happening; rig untouched
//             Dwelling   — sitting on current freq, counting down
//             Holding    — carrier detected via rigctld SQL, freq held
//                          until either operator "Continue" or carrier
//                          drops; then dwell continues from where it
//                          paused.
//
//           Everything runs on the Qt event loop — no threads. Two
//           timers: one 1-second dwell tick for UI, one 300ms SQL
//           poll while dwelling to detect carrier.
//

#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QString>
#include "FrequencyList.h"

class ScannerEngine : public QObject
{
    Q_OBJECT
public:
    enum class State { Stopped, Dwelling, Holding };
    Q_ENUM(State)

    explicit ScannerEngine(FrequencyList *list, QObject *parent = nullptr);

    State   state() const { return m_state; }
    int     currentIndex() const { return m_index; }
    int     remainingSeconds() const { return m_dwellRemaining; }
    QString rigctldStatus() const { return m_rigctldStatus; }

public slots:
    void start();          // Stopped → Dwelling on first enabled entry
    void stop();           // any → Stopped
    void togglePause();    // start/stop toggle
    void skipCurrent();    // hop to next enabled entry immediately
    void releaseHold();    // exit Holding, resume dwell countdown

signals:
    void stateChanged(ScannerEngine::State s);
    void currentEntryChanged(int index);   // -1 = none
    void remainingChanged(int secondsLeft);
    void rigctldStatusChanged(const QString &msg);   // "connected" / "error: …"

private slots:
    void onDwellTick();
    void onSqlPoll();
    void onRigctldConnected();
    void onRigctldDisconnected();
    void onRigctldError();

private:
    // Advance to next enabled entry (wraps). Returns false if no
    // enabled entries at all (auto-stop).
    bool  hopToNextEnabled();
    void  tuneCurrent();     // send F + M commands to rigctld
    bool  isCarrierPresent(); // synchronous rigctld query — used only
                              // during Dwelling to decide hold entry
    void  setState(State s);

    // rigctld I/O helpers — synchronous request/response with short
    // timeout. Returns response line (without trailing \n) or empty
    // string on error.
    QString rigctldQuery(const QString &cmd, int timeoutMs = 500);

    FrequencyList *m_list;
    State          m_state = State::Stopped;
    int            m_index = -1;              // current entry in FrequencyList
    int            m_dwellRemaining = 0;      // seconds left in current dwell

    QTimer        *m_dwellTimer = nullptr;    // 1s tick
    QTimer        *m_sqlTimer   = nullptr;    // 300ms while dwelling

    QTcpSocket    *m_sock = nullptr;
    QString        m_rigctldStatus = "not connected";
};
