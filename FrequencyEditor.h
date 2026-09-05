//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : Add/edit dialog for a single FreqEntry — label, freq (MHz),
//           mode, passband. Used for both "+ Add" and inline "Edit".
//

#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include "FrequencyList.h"

class FrequencyEditor : public QDialog
{
    Q_OBJECT
public:
    // If `initial.freqHz > 0`, dialog opens in "Edit" mode with the
    // fields prefilled and Save button labelled "Update".
    explicit FrequencyEditor(const FreqEntry &initial = {},
                             QWidget *parent = nullptr);

    FreqEntry result() const { return m_result; }

private slots:
    void onAccept();

private:
    FreqEntry       m_result;
    QLineEdit      *m_label;
    QDoubleSpinBox *m_freqMhz;
    QComboBox      *m_mode;
    QSpinBox       *m_bwHz;
};
