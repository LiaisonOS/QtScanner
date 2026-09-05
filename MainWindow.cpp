//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : MainWindow — implementation.
//

#include "MainWindow.h"
#include "FrequencyEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMessageBox>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_list(new FrequencyList(this))
    , m_engine(nullptr)
{
    setWindowTitle(tr("QtScanner"));
    resize(820, 520);
    setStyleSheet(
        "QMainWindow, QWidget { background: #121212; color: #e0e0e0; }"
        "QLabel { color: #e0e0e0; }"
        "QSpinBox { background: #1e1e1e; color: #e0e0e0; border: 1px solid #333; "
        "           border-radius: 4px; padding: 3px 6px; }"
        "QTableWidget { background: #0d0d0d; color: #e0e0e0; gridline-color: #2a2a2a; }"
        "QTableWidget::item { color: #e0e0e0; padding: 2px 6px; }"
        "QTableWidget::item:selected { background: #4a2a00; color: #ffa500; }"
        "QHeaderView::section { background: #1e1e1e; color: #e0e0e0; "
        "                       border: 0; padding: 4px; font-weight: bold; }"
    );

    m_engine = new ScannerEngine(m_list, this);

    // ── Top bar ──────────────────────────────────────────────────────────
    m_dwellSpin = new QSpinBox();
    m_dwellSpin->setRange(1, 300);
    m_dwellSpin->setSuffix(tr(" s dwell"));
    m_dwellSpin->setValue(m_list->dwellSeconds());
    m_dwellSpin->setFixedWidth(120);

    // Carrier-hold toggle. Off for HF band-scan (SQL always open makes
    // DCD/STRENGTH useless as an activity signal). On for VHF/UHF
    // monitoring where SQL closes between transmissions.
    m_holdChk = new QCheckBox(tr("Carrier hold"));
    m_holdChk->setChecked(m_list->carrierHoldEnabled());
    m_holdChk->setStyleSheet(
        "QCheckBox { color: #e0e0e0; spacing: 6px; }"
        "QCheckBox::indicator { width: 16px; height: 16px; }");
    m_holdChk->setToolTip(tr(
        "When ON, scanner pauses on any freq with a detected carrier "
        "(rigctld DCD or STRENGTH). Turn OFF for HF band-scan where "
        "SQL is always open."));

    m_addBtn = new QPushButton(tr("+ Add"));
    m_addBtn->setStyleSheet(
        "QPushButton { background: #2a2a2a; color: #e0e0e0; border: 1px solid #444; "
        "              border-radius: 4px; padding: 5px 14px; }"
        "QPushButton:hover { background: #3a3a3a; }");

    m_statusRig = new QLabel(tr("rigctld: connecting…"));
    m_statusRig->setStyleSheet("color: #888; font-size: 9pt;");

    auto *topBar = new QHBoxLayout();
    topBar->addWidget(new QLabel(tr("QtScanner")));
    topBar->addStretch();
    topBar->addWidget(m_statusRig);
    topBar->addSpacing(20);
    topBar->addWidget(m_holdChk);
    topBar->addSpacing(10);
    topBar->addWidget(m_dwellSpin);
    topBar->addWidget(m_addBtn);

    // ── Table ────────────────────────────────────────────────────────────
    m_table = new QTableWidget(0, 6);
    m_table->setHorizontalHeaderLabels(
        {tr(""), tr("Label"), tr("Freq (MHz)"), tr("Mode"), tr("BW (Hz)"), tr("")});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // ── Status + Play/Pause bottom bar ───────────────────────────────────
    m_statusNow = new QLabel(tr("Idle"));
    m_statusNow->setStyleSheet("color: #ffa500; font-size: 12pt; font-weight: bold;");

    m_playBtn = new QPushButton(tr("▶  START SCAN"));
    m_playBtn->setStyleSheet(
        "QPushButton { background: #ffa500; color: #000000; font-weight: bold; "
        "              border: none; border-radius: 6px; padding: 12px 26px; "
        "              font-size: 14pt; }"
        "QPushButton:hover { background: #ffb733; }");

    m_skipBtn = new QPushButton(tr("↷ Skip"));
    m_skipBtn->setStyleSheet(
        "QPushButton { background: #2a2a2a; color: #e0e0e0; border: 1px solid #444; "
        "              border-radius: 6px; padding: 12px 20px; font-size: 12pt; }"
        "QPushButton:hover { background: #3a3a3a; }"
        "QPushButton:disabled { color: #555; }");
    m_skipBtn->setEnabled(false);

    auto *bottomBar = new QHBoxLayout();
    bottomBar->addWidget(m_statusNow, 1);
    bottomBar->addWidget(m_skipBtn);
    bottomBar->addWidget(m_playBtn);

    auto *hint = new QLabel(tr("Space = Play/Pause     Right Arrow = Skip"));
    hint->setStyleSheet("color: #666; font-size: 9pt;");
    hint->setAlignment(Qt::AlignCenter);

    // ── Layout ───────────────────────────────────────────────────────────
    auto *central = new QWidget();
    auto *layout  = new QVBoxLayout(central);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(10);
    layout->addLayout(topBar);
    layout->addWidget(m_table);
    layout->addLayout(bottomBar);
    layout->addWidget(hint);
    setCentralWidget(central);

    // ── Signals ──────────────────────────────────────────────────────────
    connect(m_addBtn,     &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(m_playBtn,    &QPushButton::clicked, this, &MainWindow::onPlayPauseClicked);
    connect(m_skipBtn,    &QPushButton::clicked, this, &MainWindow::onSkipClicked);
    connect(m_dwellSpin,  QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onDwellChanged);
    connect(m_holdChk,    &QCheckBox::toggled, this, [this](bool on) {
        m_list->setCarrierHoldEnabled(on);
    });
    connect(m_table,      &QTableWidget::cellChanged,
            this, &MainWindow::onCellChanged);

    connect(m_list,       &FrequencyList::changed, this, &MainWindow::reloadTable);
    connect(m_engine,     &ScannerEngine::stateChanged,
            this, &MainWindow::onEngineStateChanged);
    connect(m_engine,     &ScannerEngine::currentEntryChanged,
            this, &MainWindow::onCurrentEntryChanged);
    connect(m_engine,     &ScannerEngine::remainingChanged,
            this, &MainWindow::onRemainingChanged);
    connect(m_engine,     &ScannerEngine::rigctldStatusChanged,
            this, &MainWindow::onRigctldStatusChanged);

    reloadTable();
}

void MainWindow::reloadTable()
{
    m_suppressCellChange = true;
    m_table->setRowCount(0);
    const auto &entries = m_list->entries();
    for (int i = 0; i < entries.size(); ++i) {
        const auto &e = entries[i];
        int row = m_table->rowCount();
        m_table->insertRow(row);

        // Col 0 — enable checkbox
        auto *cb = new QTableWidgetItem();
        cb->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        cb->setCheckState(e.enabled ? Qt::Checked : Qt::Unchecked);
        m_table->setItem(row, 0, cb);

        // Col 1 — label
        m_table->setItem(row, 1, new QTableWidgetItem(e.label));
        // Col 2 — freq (MHz, 5 decimals)
        m_table->setItem(row, 2, new QTableWidgetItem(
            QString::number(e.freqHz / 1e6, 'f', 5)));
        // Col 3 — mode
        m_table->setItem(row, 3, new QTableWidgetItem(e.mode));
        // Col 4 — bw (show "default" when 0 = let rig pick)
        m_table->setItem(row, 4, new QTableWidgetItem(
            e.bwHz == 0 ? tr("default") : QString::number(e.bwHz)));

        // Col 5 — Edit / Delete inline buttons
        auto *actWidget = new QWidget();
        auto *actLayout = new QHBoxLayout(actWidget);
        actLayout->setContentsMargins(4, 0, 4, 0);
        actLayout->setSpacing(4);
        auto *editBtn = new QPushButton("✎");
        auto *delBtn  = new QPushButton("🗑");
        editBtn->setFixedWidth(28);
        delBtn->setFixedWidth(28);
        editBtn->setStyleSheet(
            "QPushButton { background: #2a2a2a; color: #ffa500; border: 0; }"
            "QPushButton:hover { background: #3a3a3a; }");
        delBtn->setStyleSheet(
            "QPushButton { background: #2a2a2a; color: #ff6060; border: 0; }"
            "QPushButton:hover { background: #3a3a3a; }");
        actLayout->addWidget(editBtn);
        actLayout->addWidget(delBtn);
        actLayout->addStretch();
        m_table->setCellWidget(row, 5, actWidget);
        connect(editBtn, &QPushButton::clicked, this, [this, row]() { onEditRow(row); });
        connect(delBtn,  &QPushButton::clicked, this, [this, row]() { onDeleteRow(row); });
    }
    m_suppressCellChange = false;
}

void MainWindow::onAddClicked()
{
    FrequencyEditor dlg({}, this);
    if (dlg.exec() != QDialog::Accepted) return;
    m_list->addEntry(dlg.result());
}

void MainWindow::onEditRow(int row)
{
    if (row < 0 || row >= m_list->entries().size()) return;
    FrequencyEditor dlg(m_list->entries()[row], this);
    if (dlg.exec() != QDialog::Accepted) return;
    // Preserve current enabled state — dialog doesn't manage it
    FreqEntry e = dlg.result();
    e.enabled = m_list->entries()[row].enabled;
    m_list->updateEntry(row, e);
}

void MainWindow::onDeleteRow(int row)
{
    if (row < 0 || row >= m_list->entries().size()) return;
    QString lbl = m_list->entries()[row].label;
    auto ans = QMessageBox::question(this, tr("Delete"),
        tr("Delete \"%1\"?").arg(lbl));
    if (ans != QMessageBox::Yes) return;
    m_list->removeEntry(row);
}

void MainWindow::onCellChanged(int row, int col)
{
    if (m_suppressCellChange) return;
    if (col == 0) {
        // Enable checkbox toggled
        bool on = m_table->item(row, 0)->checkState() == Qt::Checked;
        m_list->setEnabled(row, on);
    }
    // Other cells are non-editable — Edit button handles them via dialog
}

void MainWindow::onDwellChanged(int value)
{
    m_list->setDwellSeconds(value);
}

void MainWindow::onPlayPauseClicked()
{
    m_engine->togglePause();
}

void MainWindow::onSkipClicked()
{
    m_engine->skipCurrent();
}

void MainWindow::onEngineStateChanged(ScannerEngine::State s)
{
    switch (s) {
    case ScannerEngine::State::Stopped:
        m_playBtn->setText(tr("▶  START SCAN"));
        m_playBtn->setStyleSheet(
            "QPushButton { background: #ffa500; color: #000; font-weight: bold; "
            "              border: none; border-radius: 6px; padding: 12px 26px; "
            "              font-size: 14pt; }"
            "QPushButton:hover { background: #ffb733; }");
        m_statusNow->setText(tr("Idle"));
        m_statusNow->setStyleSheet("color: #888; font-size: 12pt;");
        m_skipBtn->setEnabled(false);
        break;
    case ScannerEngine::State::Dwelling:
        m_playBtn->setText(tr("⏸  PAUSE"));
        m_playBtn->setStyleSheet(
            "QPushButton { background: #4a4a4a; color: #fff; font-weight: bold; "
            "              border: none; border-radius: 6px; padding: 12px 26px; "
            "              font-size: 14pt; }"
            "QPushButton:hover { background: #5a5a5a; }");
        m_statusNow->setStyleSheet("color: #ffa500; font-size: 12pt; font-weight: bold;");
        m_skipBtn->setEnabled(true);
        break;
    case ScannerEngine::State::Holding:
        m_playBtn->setText(tr("⏸  PAUSE"));
        m_statusNow->setStyleSheet("color: #ff6060; font-size: 12pt; font-weight: bold;");
        m_skipBtn->setEnabled(true);
        break;
    }
}

void MainWindow::onCurrentEntryChanged(int index)
{
    // Highlight the current row so operator can see where scanner is.
    m_table->clearSelection();
    if (index >= 0 && index < m_table->rowCount()) {
        m_table->selectRow(index);
    }
}

void MainWindow::onRemainingChanged(int seconds)
{
    int idx = m_engine->currentIndex();
    if (idx < 0 || idx >= m_list->entries().size()) return;
    const auto &e = m_list->entries()[idx];
    QString state = (m_engine->state() == ScannerEngine::State::Holding)
        ? tr("[CARRIER — held]") : tr("[dwell %1s]").arg(seconds);
    m_statusNow->setText(tr("%1 — %2 MHz  %3")
        .arg(e.label)
        .arg(QString::number(e.freqHz / 1e6, 'f', 5))
        .arg(state));
}

void MainWindow::onRigctldStatusChanged(const QString &msg)
{
    m_statusRig->setText(tr("rigctld: %1").arg(msg));
    if (msg == "connected")
        m_statusRig->setStyleSheet("color: #40cc60; font-size: 9pt;");
    else
        m_statusRig->setStyleSheet("color: #ff6060; font-size: 9pt;");
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Space bar → play/pause. Only when not focused on a text input, so
    // typing " " in an editor doesn't accidentally toggle the scanner.
    if (event->key() == Qt::Key_Space) {
        QWidget *fw = focusWidget();
        if (!qobject_cast<QLineEdit*>(fw)
            && !qobject_cast<QSpinBox*>(fw)
            && !qobject_cast<QDoubleSpinBox*>(fw)) {
            onPlayPauseClicked();
            event->accept();
            return;
        }
    }
    // Right arrow → skip
    if (event->key() == Qt::Key_Right) {
        if (m_engine->state() != ScannerEngine::State::Stopped) {
            onSkipClicked();
            event->accept();
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}
