//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : QtScanner main window — freq list table + scan controls.
//

#pragma once

#include <QMainWindow>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include "FrequencyList.h"
#include "ScannerEngine.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    // Space bar = play/pause; Right arrow = skip.
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void reloadTable();
    void onAddClicked();
    void onEditRow(int row);
    void onDeleteRow(int row);
    void onCellChanged(int row, int col);
    void onDwellChanged(int value);
    void onPlayPauseClicked();
    void onSkipClicked();
    void onEngineStateChanged(ScannerEngine::State s);
    void onCurrentEntryChanged(int index);
    void onRemainingChanged(int seconds);
    void onRigctldStatusChanged(const QString &msg);

private:
    FrequencyList *m_list;
    ScannerEngine *m_engine;

    QTableWidget  *m_table;
    QSpinBox      *m_dwellSpin;
    QCheckBox     *m_holdChk;      // OFF for HF (SQL always open)
    QLabel        *m_statusNow;
    QLabel        *m_statusRig;
    QPushButton   *m_playBtn;
    QPushButton   *m_skipBtn;
    QPushButton   *m_addBtn;

    bool           m_suppressCellChange = false;   // avoid recursion during reload
};
