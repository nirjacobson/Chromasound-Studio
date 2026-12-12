#ifndef SUPPORTPACKSETTINGSWIDGET_H
#define SUPPORTPACKSETTINGSWIDGET_H

#include <QFileDialog>
#include <QSettings>
#include <QWidget>

#include "Chromasound_Studio.h"

namespace Ui {
class SupportPackSettingsWidget;
}

class SupportPackSettingsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SupportPackSettingsWidget(QWidget* parent = nullptr);
    ~SupportPackSettingsWidget();

    QString path() const;

private:
    Ui::SupportPackSettingsWidget* ui;

private slots:
    void browseClicked();
};

#endif // SUPPORTPACKSETTINGSWIDGET_H
