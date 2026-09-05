//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : FrequencyEditor — implementation.
//

#include "FrequencyEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>

FrequencyEditor::FrequencyEditor(const FreqEntry &initial, QWidget *parent)
    : QDialog(parent)
{
    const bool editing = (initial.freqHz > 0);
    setWindowTitle(editing ? tr("Edit Frequency") : tr("Add Frequency"));
    setModal(true);
    setMinimumWidth(460);

    setStyleSheet(
        "QDialog { background: #1a1a1a; color: #e0e0e0; }"
        "QLabel  { color: #e0e0e0; }"
        "QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox {"
        "  background: #1e1e1e; color: #e0e0e0; border: 1px solid #333333;"
        "  border-radius: 4px; padding: 4px 8px; }"
        "QComboBox QAbstractItemView {"
        "  background: #1e1e1e; color: #e0e0e0;"
        "  selection-background-color: #ffa500; selection-color: #000000; }"
    );

    m_label = new QLineEdit(this);
    m_label->setPlaceholderText("40m NCS Net");
    m_label->setText(initial.label);

    m_freqMhz = new QDoubleSpinBox(this);
    m_freqMhz->setDecimals(5);
    m_freqMhz->setRange(0.03, 3000.0);   // 30 kHz to 3 GHz
    m_freqMhz->setSuffix(" MHz");
    m_freqMhz->setValue(initial.freqHz > 0 ? initial.freqHz / 1e6 : 14.30000);
    m_freqMhz->setSingleStep(0.001);

    m_mode = new QComboBox(this);
    m_mode->addItems({"USB", "LSB", "FM", "AM", "CW"});
    if (!initial.mode.isEmpty()) {
        int i = m_mode->findText(initial.mode);
        if (i >= 0) m_mode->setCurrentIndex(i);
    }

    m_bwHz = new QSpinBox(this);
    // 0 = "let hamlib pick the default passband for this mode". Safest
    // choice on Yaesu / Icom that reject non-supported filter widths
    // (a Yaesu FT-857 will silently ignore `M LSB 2400` even though
    // `M USB 2400` works — its LSB filter runs different steps).
    m_bwHz->setRange(0, 25000);
    m_bwHz->setSuffix(" Hz");
    m_bwHz->setSpecialValueText(tr("0 (rig default)"));
    m_bwHz->setSingleStep(100);
    m_bwHz->setValue(initial.bwHz > 0 ? initial.bwHz : 0);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    form->setSpacing(10);
    form->addRow(tr("Label*:"),     m_label);
    form->addRow(tr("Frequency*:"), m_freqMhz);
    form->addRow(tr("Mode:"),       m_mode);
    form->addRow(tr("Bandwidth:"),  m_bwHz);

    auto *hint = new QLabel(tr(
        "Frequency is the DIAL freq (what you set the radio to). "
        "Mode + bandwidth are sent to the rig via rigctld on each hop."),
        this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #999; font-size: 9pt;");
    hint->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    hint->setMinimumWidth(0);

    auto *saveBtn   = new QPushButton(editing ? tr("Update") : tr("Save"), this);
    auto *cancelBtn = new QPushButton(tr("Cancel"), this);
    saveBtn->setStyleSheet(
        "QPushButton { background: #ffa500; color: #000000; font-weight: bold;"
        "              border: none; border-radius: 4px; padding: 6px 20px; }"
        "QPushButton:hover { background: #ffb733; }");
    cancelBtn->setStyleSheet(
        "QPushButton { background: #333333; color: white; border: none;"
        "              border-radius: 4px; padding: 6px 20px; }"
        "QPushButton:hover { background: #444444; }");

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch();
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(12);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addLayout(btnRow);

    connect(saveBtn,   &QPushButton::clicked, this, &FrequencyEditor::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void FrequencyEditor::onAccept()
{
    QString label = m_label->text().trimmed();
    if (label.isEmpty()) {
        QMessageBox::warning(this, tr("Missing field"),
                             tr("Label is required."));
        m_label->setFocus();
        return;
    }
    m_result.label   = label;
    m_result.freqHz  = static_cast<quint64>(m_freqMhz->value() * 1e6);
    m_result.mode    = m_mode->currentText();
    m_result.bwHz    = m_bwHz->value();
    m_result.enabled = true;
    accept();
}
