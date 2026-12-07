#ifndef PRODUCTIONSONGMAKERDIALOG_H
#define PRODUCTIONSONGMAKERDIALOG_H

#include <fstream>

#include <QMainWindow>
#include <QListWidgetItem>
#include <QMovie>
#include <QThread>
#include <QTimer>
#include <QFontDatabase>

#include <sstream>
#include <curlpp/cURLpp.hpp>
#include <curlpp/Easy.hpp>
#include <curlpp/Options.hpp>
#include <jsoncpp/json/value.h>
#include <jsoncpp/json/reader.h>
#include <jsoncpp/json/writer.h>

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

private slots:
    void instrumentDoubleClicked(QListWidgetItem *item);
    void upClicked();
    void downClicked();
    void addClicked();
    void removeClicked();
    void okClicked();
    void fileMenuAboutToShow();

    void openEnsembleClicked();
    void saveEnsembleClicked();
};

struct SongGenerationArgs {
    QString style;
    QString genre;
    QString octaves;
    QStringList instruments;
    int bars;
    int tempo;
    bool loop;
};

class SongGenerationWorker : public QThread {
    Q_OBJECT

public:
    explicit SongGenerationWorker(QObject *parent = nullptr);

    void generate_song(const SongGenerationArgs& args);

protected:
    void run() override {
        generate_and_download_song();
    }

private:
    QString _style;
    QString _genre;
    QString _octaves;
    QStringList _instruments;
    int _bars;
    int _tempo;
    bool _loop;

    static QString extract_file_id(const Json::Value& message);
    void generate_and_download_song() const;
    QString generate_file(const QString& apiKey) const;

    void download_file(const QString& apiKey, const QString& fileId) const;
};

#endif // PRODUCTIONSONGMAKERDIALOG_H
