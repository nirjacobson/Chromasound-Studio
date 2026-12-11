#include "productionsongmakerdialog.h"
#include "ui_productionsongmakerdialog.h"
#include "mainwindow.h"

ProductionSongMakerDialog::ProductionSongMakerDialog(QWidget *parent)
    : QMainWindow(parent)
    , _mainWindow(qobject_cast<MainWindow*>(parent))
    , ui(new Ui::ProductionSongMakerDialog)
    , _claudeMovie(nullptr)
    , _claudeTextAnimator(nullptr)
{
    ui->setupUi(this);

    setAcceptDrops(true);

    _claudeMovie = new QMovie(":/icons/claude-working.webp");
    _claudeMovie->jumpToFrame(0);
    QSize origSize = _claudeMovie->frameRect().size();
    if (!origSize.isValid() || origSize.isEmpty()) {
        origSize = _claudeMovie->currentPixmap().size();
    }
    int targetHeight = ui->progressIconLabel->height();
    if (origSize.height() > 0) {
        QSize targetSize = origSize.scaled(QWIDGETSIZE_MAX, targetHeight, Qt::KeepAspectRatio);
        _claudeMovie->setScaledSize(targetSize);
    }

    ui->progressIconLabel->setMovie(_claudeMovie);
    _claudeTextAnimator = new ProgressWordAnimator(ui->progressTextLabel);

    ui->progressIconLabel->hide();
    ui->progressTextLabel->hide();

    QDirListing octavesDirList(":/unison/progressions/");

    for (const auto &entry : octavesDirList) {
        QString name = entry.fileName().mid(5);
        ui->octavesComboBox->addItem(name);
    }

    ui->upPushButton->setIcon(ui->upPushButton->style()->standardIcon(QStyle::SP_ArrowUp));
    ui->downPushButton->setIcon(ui->downPushButton->style()->standardIcon(QStyle::SP_ArrowDown));

    connect(&_claudeTextTimer, &QTimer::timeout, this, [this]() {
        _claudeTextAnimator->update();
    });

    refresh();

    connect(this, &ProductionSongMakerDialog::finished, this, &ProductionSongMakerDialog::didFinish);

    connect(ui->instrumentsListWidget, &QListWidget::itemDoubleClicked, this, &ProductionSongMakerDialog::instrumentDoubleClicked);
    connect(ui->upPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::upClicked);
    connect(ui->downPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::downClicked);
    connect(ui->addPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::addClicked);
    connect(ui->removePushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::removeClicked);
    connect(ui->okPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::okClicked);
    connect(ui->menuFile, &QMenu::aboutToShow, this, &ProductionSongMakerDialog::fileMenuAboutToShow);
    connect(ui->actionOpen, &QAction::triggered, this, &ProductionSongMakerDialog::openEnsembleClicked);
    connect(ui->actionSave, &QAction::triggered, this, &ProductionSongMakerDialog::saveEnsembleClicked);
    connect(ui->actionClose, &QAction::triggered, this, &QMainWindow::close);
    ui->menubar->setNativeMenuBar(false);
}

ProductionSongMakerDialog::~ProductionSongMakerDialog()
{
    delete _claudeTextAnimator;
    delete _claudeMovie;
    delete ui;
}

void ProductionSongMakerDialog::refresh() {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    ui->stackedWidget->setCurrentIndex(!apiKey.isEmpty());
}

void ProductionSongMakerDialog::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasFormat("text/uri-list")) {
        event->acceptProposedAction();
    }
}

void ProductionSongMakerDialog::dropEvent(QDropEvent *event) {
    QByteArray data = event->mimeData()->data("text/uri-list");
    QString pathsString(data);
    QStringList paths = pathsString.split("\r\n");
    paths.removeDuplicates();
    paths.removeAll("");

    for (QString& str : paths) {
        str = str.mid(QString("file://").length());
        str = str.replace("%20", " ");
#ifdef WIN32
        str = str.startsWith('/') ? str.mid(1) : str.insert(1, ':');
#endif
    }

    QFile file(paths.first());
    QFileInfo fileInfo(file);

    if (fileInfo.suffix() == "ens") {
        load(paths.first());
    }
}

void ProductionSongMakerDialog::closeEvent(QCloseEvent *event) {
    MdiSubWindow* subwindow = dynamic_cast<MdiSubWindow*>(parent());
    subwindow->close();
}

void ProductionSongMakerDialog::load(const QString& path) {
    QFile ensFile(path);

    if (!ensFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw std::runtime_error("Could not open file for reading.");
    }

    QTextStream in(&ensFile);
    QString ensemble = in.readAll();
    QStringList instruments = ensemble.replace("\r", "").split("\n");
    for (const QString& instrument : instruments) {
        ui->instrumentsListWidget->addItem(instrument);
    }
}

void ProductionSongMakerDialog::instrumentDoubleClicked(QListWidgetItem *item)
{
    ui->instrumentsListWidget->editItem(item);
}

void ProductionSongMakerDialog::upClicked()
{
    if (ui->instrumentsListWidget->count() > 1) {
        int currentRow = ui->instrumentsListWidget->currentRow();
        if (currentRow > 0) {
            QListWidgetItem* item = ui->instrumentsListWidget->takeItem(currentRow);
            ui->instrumentsListWidget->insertItem(currentRow - 1, item);
            ui->instrumentsListWidget->setCurrentRow(currentRow - 1);
        }
    }
}

void ProductionSongMakerDialog::downClicked()
{
    if (ui->instrumentsListWidget->count() > 1) {
        int currentRow = ui->instrumentsListWidget->currentRow();
        if (currentRow >= 0 && currentRow < ui->instrumentsListWidget->count() - 1) {
            QListWidgetItem* item = ui->instrumentsListWidget->takeItem(currentRow);
            ui->instrumentsListWidget->insertItem(currentRow + 1, item);
            ui->instrumentsListWidget->setCurrentRow(currentRow + 1);
        }
    }
}

void ProductionSongMakerDialog::addClicked()
{
    QListWidgetItem* newItem = new QListWidgetItem();
    newItem->setText("[Instrument name]");
    newItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
    ui->instrumentsListWidget->insertItem(ui->instrumentsListWidget->count(), newItem);
}

void ProductionSongMakerDialog::removeClicked()
{
    if (ui->instrumentsListWidget->selectedItems().size() == 1) {
        int currentRow = ui->instrumentsListWidget->currentRow();
        ui->instrumentsListWidget->takeItem(currentRow);
    }
}

void ProductionSongMakerDialog::okClicked() {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    ui->styleComboBox->setDisabled(true);
    ui->genreComboBox->setDisabled(true);
    ui->octavesComboBox->setDisabled(true);
    ui->barsSpinBox->setDisabled(true);
    ui->tempoSpinBox->setDisabled(true);
    ui->instrumentsListWidget->setDisabled(true);
    ui->upPushButton->setDisabled(true);
    ui->downPushButton->setDisabled(true);
    ui->addPushButton->setDisabled(true);
    ui->removePushButton->setDisabled(true);
    ui->okPushButton->setDisabled(true);

    _claudeTextAnimator->reset();
    ui->progressIconLabel->show();
    ui->progressTextLabel->show();
    _claudeMovie->start();
    _claudeTextTimer.start(1000/60);

    generate_file(apiKey);
}

void ProductionSongMakerDialog::fileMenuAboutToShow() {
    ui->actionOpen->setVisible(ui->stackedWidget->currentIndex() > 0);
    ui->actionSave->setVisible(ui->stackedWidget->currentIndex() > 0);
    for (QAction *action : ui->menuFile->actions()) {
        if (action->isSeparator()) {
            action->setVisible(ui->stackedWidget->currentIndex() > 0);
            break;
        }
    }
}

void ProductionSongMakerDialog::openEnsembleClicked() {
    QString path = QFileDialog::getOpenFileName(this, tr("Open file"), "", "Ensemble files (*.ens)", nullptr, QFileDialog::DontUseNativeDialog);

    if (!path.isNull()) {
        load(path);
    }
}

void ProductionSongMakerDialog::saveEnsembleClicked() {
    QString path = QFileDialog::getSaveFileName(this, tr("Save ensemble"), QString("%1.ens").arg(ui->genreComboBox->currentText()), "Ensembles (*.ens)", nullptr, QFileDialog::DontUseNativeDialog);

    if (!path.isNull()) {
        QStringList instruments;
        for (int i = 0; i < ui->instrumentsListWidget->count(); ++i) {
            if (QListWidgetItem *item = ui->instrumentsListWidget->item(i)) {
                instruments.append(item->text());
            }
        }

        QFile ensFile(path);
        if (!ensFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            throw std::runtime_error("Could not open file for writing.");
        }
        QTextStream out(&ensFile);
        out << instruments.join("\n");
        ensFile.close();
    }
}

void ProductionSongMakerDialog::didFinish(bool success) {
    if (success) {
        QString filePath = QDir::temp().absoluteFilePath(QString("%1%2_%3bpm.mid")
                .arg(ui->styleComboBox->currentText())
                .arg(ui->genreComboBox->currentText())
                .arg(QString::number(ui->tempoSpinBox->value()))
                .replace("/", ""));

        LoadMultiTrackMIDICommand* loadCommand = new LoadMultiTrackMIDICommand(_mainWindow, filePath);
        _mainWindow->app()->undoStack().push(loadCommand);
        _mainWindow->setStatusMessage("Enjoy!");
    }

    _claudeTextTimer.stop();
    _claudeMovie->stop();

    ui->progressTextLabel->hide();
    ui->progressIconLabel->hide();

    ui->styleComboBox->setEnabled(true);
    ui->genreComboBox->setEnabled(true);
    ui->octavesComboBox->setEnabled(true);
    ui->barsSpinBox->setEnabled(true);
    ui->tempoSpinBox->setEnabled(true);
    ui->instrumentsListWidget->setEnabled(true);
    ui->upPushButton->setEnabled(true);
    ui->downPushButton->setEnabled(true);
    ui->addPushButton->setEnabled(true);
    ui->removePushButton->setEnabled(true);
    ui->okPushButton->setEnabled(true);
}

QString ProductionSongMakerDialog::extract_file_id(const QJsonDocument &message) {
    const QJsonArray& contentArray = message["content"].toArray();

    for (const auto& block : contentArray) {
        if (block.toObject()["type"].toString() == "bash_code_execution_tool_result") {
            const QJsonObject& innerContent = block.toObject()["content"].toObject();
            if (innerContent["type"].toString() == "bash_code_execution_result" &&
                innerContent["content"].isArray()) {
                for (const auto& outputItem : innerContent["content"].toArray()) {
                    if (outputItem.toObject().contains("file_id")) {
                        return outputItem.toObject()["file_id"].toString();
                    }
                }
            }
        }
    }

    return "";
}

void ProductionSongMakerDialog::generate_file(const QString &apiKey) {
    QFile promptFile(":/prompts/makesong.txt");

    if (!promptFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw std::runtime_error("Could not open file for reading.");
    }

    QTextStream in(&promptFile);
    QString prompt = in.readAll();

    QStringList instruments;
    for (int i = 0; i < ui->instrumentsListWidget->count(); ++i) {
        if (QListWidgetItem *item = ui->instrumentsListWidget->item(i)) {
            instruments.append(item->text());
        }
    }

    prompt = prompt.replace("$STYLE", ui->styleComboBox->currentText())
        .replace("$GENRE", ui->genreComboBox->currentText())
        .replace("$OCTAVES", ui->octavesComboBox->currentText())
        .replace("$INSTRUMENTS", instruments.join(", "))
        .replace("$BARS", QString::number(ui->barsSpinBox->value()))
        .replace("$TEMPO", QString::number(ui->tempoSpinBox->value()))
        .replace("$SHOULD_ENDING", ui->loopCheckBox->isChecked() ? "should not" : "should")
        .replace("$CAN_LOOP", ui->loopCheckBox->isChecked() ? "can" : "cannot")
        .replace("\n", " ");

    auto* manager = new QNetworkAccessManager();

    QUrl url("https://api.anthropic.com/v1/messages");
    QNetworkRequest request(url);
    request.setRawHeader("x-api-key", apiKey.toStdString().c_str());
    request.setRawHeader("anthropic-version", "2026-10-21");
    request.setRawHeader("content-type", "application/json");

    QJsonObject json;
    json["model"] = "claude-opus-5-5";
    json["max_tokens"] = 65536;

    QJsonObject outputConfig;
    outputConfig["effort"] = "high";
    json["output_config"] = outputConfig;

    QJsonObject userMessage;
    userMessage["role"] = "user";
    userMessage["content"] = prompt.toStdString().c_str();

    QJsonArray messages;
    messages.append(userMessage);
    json["messages"] = messages;

    QJsonObject codeExecTool;
    codeExecTool["type"] = "code_execution_20260521";
    codeExecTool["name"] = "code_execution";

    QJsonArray tools;
    tools.append(codeExecTool);
    json["tools"] = tools;

    QByteArray payload = QJsonDocument(json).toJson(QJsonDocument::Compact);

    QNetworkReply* reply = manager->post(request, payload);

    QObject::connect(reply, &QNetworkReply::finished,[this, reply, manager, apiKey] {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray responseData = reply->readAll();
            QJsonDocument responseDoc = QJsonDocument::fromJson(responseData);
            QString fileId = extract_file_id(responseDoc);

            download_file(apiKey, fileId);
        } else {
            QMessageBox::critical(this, tr("Error"),
                tr("An error occurred while asking Claude to generate the song."));
            emit finished(false);
        }


        reply->deleteLater();
        manager->deleteLater();
    });
}

void ProductionSongMakerDialog::download_file(const QString &apiKey, const QString &fileId) {
    if (fileId.isEmpty()) {
        QMessageBox::critical(this, tr("Error"),
            tr("For some reason, Claude did not generate the song. Please try again."));
        emit finished(false);
        return;
    }

    auto* manager = new QNetworkAccessManager();

    QUrl url("https://api.anthropic.com/v1/files/" + fileId + "/content");
    QNetworkRequest request(url);
    request.setRawHeader("x-api-key", apiKey.toStdString().c_str());
    request.setRawHeader("anthropic-version", "2026-10-21");
    request.setRawHeader("Accept", "application/octet-stream");

    QString filePath = QDir::temp().absoluteFilePath(QString("%1%2_%3bpm.mid")
            .arg(ui->styleComboBox->currentText())
            .arg(ui->genreComboBox->currentText())
            .arg(QString::number(ui->tempoSpinBox->value()))
            .replace("/", ""));

    QFile* file = new QFile(filePath);
    if (!file->open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, tr("Error"),
            tr("An error occurred while trying to create the song file locally."));
        emit finished(false);
        return;
    }

    QNetworkReply* reply = manager->get(request);

    QObject::connect(reply, &QNetworkReply::readyRead, [reply, file]() {
        if (file->isOpen()) {
            file->write(reply->readAll());
        }
    });

    QObject::connect(reply, &QNetworkReply::finished, [this, reply, file]() {
        if (reply->error() == QNetworkReply::NoError) {
            file->flush();
            file->close();
        } else {
            QMessageBox::critical(this, tr("Error"),
                tr("An error occurred while trying to download the song from Claude."));
            file->close();
            file->remove();
        }

        emit finished(reply->error() == QNetworkReply::NoError);

        file->deleteLater();
        reply->deleteLater();
    });

}
