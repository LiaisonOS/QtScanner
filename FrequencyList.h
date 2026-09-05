//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : Persisted list of scan frequencies + global dwell setting.
//           Stored at ~/.config/liaisonos/scanner.json. Each entry has
//           a label, freq_hz, mode (USB/LSB/FM/AM/CW), passband bw_hz,
//           and an enabled flag. Scanner engine iterates only the
//           enabled entries.
//

#pragma once

#include <QObject>
#include <QString>
#include <QList>

struct FreqEntry {
    QString label;      // "APRS", "40m NCS Net", …
    quint64 freqHz = 0; // dial freq in Hz
    QString mode  = "USB";  // USB / LSB / FM / AM / CW
    int     bwHz  = 2400;   // passband width in Hz
    bool    enabled = true;
};

class FrequencyList : public QObject
{
    Q_OBJECT
public:
    explicit FrequencyList(QObject *parent = nullptr);

    // Persistence
    void load();
    void save() const;

    // Read
    const QList<FreqEntry> &entries() const { return m_entries; }
    int  dwellSeconds() const { return m_dwellSeconds; }
    bool carrierHoldEnabled() const { return m_carrierHold; }

    // Mutate — each triggers a save() + emits changed()
    void setDwellSeconds(int s);
    void setCarrierHoldEnabled(bool on);
    void addEntry(const FreqEntry &e);
    void updateEntry(int index, const FreqEntry &e);
    void removeEntry(int index);
    void setEnabled(int index, bool on);

signals:
    void changed();

private:
    void ensureDir() const;

    QString          m_path;
    int              m_dwellSeconds = 5;
    bool             m_carrierHold  = true;  // off for HF (SQL always open)
    QList<FreqEntry> m_entries;
};
