//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : FrequencyList — implementation.
//

#include "FrequencyList.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

FrequencyList::FrequencyList(QObject *parent)
    : QObject(parent)
{
    QString base = QStandardPaths::writableLocation(
        QStandardPaths::GenericConfigLocation);
    m_path = base + "/liaisonos/scanner.json";
    load();
}

void FrequencyList::ensureDir() const
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
}

void FrequencyList::load()
{
    m_entries.clear();
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) return;
    auto doc = QJsonDocument::fromJson(f.readAll());
    auto root = doc.object();
    m_dwellSeconds = root.value("dwell_seconds").toInt(5);
    if (m_dwellSeconds < 1) m_dwellSeconds = 5;
    m_carrierHold  = root.value("carrier_hold").toBool(true);
    for (const auto &v : root.value("frequencies").toArray()) {
        QJsonObject o = v.toObject();
        FreqEntry e;
        e.label   = o.value("label").toString();
        e.freqHz  = static_cast<quint64>(o.value("freq_hz").toDouble());
        e.mode    = o.value("mode").toString("USB");
        e.bwHz    = o.value("bw_hz").toInt(2400);
        e.enabled = o.value("enabled").toBool(true);
        if (e.freqHz > 0) m_entries.append(e);
    }
}

void FrequencyList::save() const
{
    ensureDir();
    QJsonObject root;
    root["dwell_seconds"] = m_dwellSeconds;
    root["carrier_hold"]  = m_carrierHold;
    QJsonArray arr;
    for (const auto &e : m_entries) {
        QJsonObject o;
        o["label"]   = e.label;
        // freq_hz stored as double (JSON has no uint64) — safe up to 2^53
        // which is way more than any radio freq we care about.
        o["freq_hz"] = static_cast<double>(e.freqHz);
        o["mode"]    = e.mode;
        o["bw_hz"]   = e.bwHz;
        o["enabled"] = e.enabled;
        arr.append(o);
    }
    root["frequencies"] = arr;
    QFile f(m_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void FrequencyList::setDwellSeconds(int s)
{
    if (s < 1) s = 1;
    if (m_dwellSeconds == s) return;
    m_dwellSeconds = s;
    save();
    emit changed();
}

void FrequencyList::setCarrierHoldEnabled(bool on)
{
    if (m_carrierHold == on) return;
    m_carrierHold = on;
    save();
    emit changed();
}

void FrequencyList::addEntry(const FreqEntry &e)
{
    if (e.freqHz == 0) return;
    m_entries.append(e);
    save();
    emit changed();
}

void FrequencyList::updateEntry(int index, const FreqEntry &e)
{
    if (index < 0 || index >= m_entries.size()) return;
    m_entries[index] = e;
    save();
    emit changed();
}

void FrequencyList::removeEntry(int index)
{
    if (index < 0 || index >= m_entries.size()) return;
    m_entries.removeAt(index);
    save();
    emit changed();
}

void FrequencyList::setEnabled(int index, bool on)
{
    if (index < 0 || index >= m_entries.size()) return;
    if (m_entries[index].enabled == on) return;
    m_entries[index].enabled = on;
    save();
    emit changed();
}
