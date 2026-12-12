#ifndef PRODUCTIONSONGMAKERDIALOG_H
#define PRODUCTIONSONGMAKERDIALOG_H

#include <fstream>

#include <QMainWindow>
#include <QTreeWidgetItem>
#include <QMovie>
#include <QThread>
#include <QTimer>
#include <QFontDatabase>
#include <QDirIterator>

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>

#include "progresswordanimator.h"

namespace Ui {
class ProductionSongMakerDialog;
}

class MainWindow;

class ProductionSongMakerDialog : public QMainWindow
{
    Q_OBJECT

public:
    explicit ProductionSongMakerDialog(QWidget *parent = nullptr);
    ~ProductionSongMakerDialog();

    void refresh();

signals:
    void finished(bool success);

protected:
    void dragEnterEvent(QDragEnterEvent* event);
    void dropEvent(QDropEvent* event);
    void closeEvent(QCloseEvent* event);

private:
    Ui::ProductionSongMakerDialog *ui;
    MainWindow* _mainWindow;
    QMovie* _claudeMovie;
    ProgressWordAnimator* _claudeTextAnimator;
    QTimer _claudeTextTimer;

    void load(const QString &path);
    void loadPresets();

    QString extract_file_id(const QJsonDocument& message);
    void generate_file(const QString& apiKey);
    void download_file(const QString& apiKey, const QString& fileId);

private slots:
    void instrumentDoubleClicked(QTreeWidgetItem *item, int column);
    void drumClicked();
    void upClicked();
    void downClicked();
    void addClicked();
    void addPresetClicked();
    void instrumentSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void presetSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void removeClicked();
    void okClicked();
    void fileMenuAboutToShow();

    void openEnsembleClicked();
    void saveEnsembleClicked();
    void didFinish(bool success);
};

#endif // PRODUCTIONSONGMAKERDIALOG_H
