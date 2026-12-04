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

    _claudeMovie = new QMovie(":/icons/claude-working.webp");
    _claudeMovie->setScaledSize(ui->progressIconLabel->size());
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

    connect(ui->instrumentsListWidget, &QListWidget::itemDoubleClicked, this, &ProductionSongMakerDialog::instrumentDoubleClicked);
    connect(ui->upPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::upClicked);
    connect(ui->downPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::downClicked);
    connect(ui->addPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::addClicked);
    connect(ui->removePushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::removeClicked);
    connect(ui->okPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::okClicked);
}

ProductionSongMakerDialog::~ProductionSongMakerDialog()
{
    delete _claudeTextAnimator;
    delete _claudeMovie;
    delete ui;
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
    SongGenerationWorker* worker = new SongGenerationWorker(this);
    connect(worker, &SongGenerationWorker::finished, this, [this,worker]() {
        delete worker;

        _mainWindow->loadEmptyTemplate();

        QString filePath = QDir::temp().absoluteFilePath("song.mid");

        LoadMultiTrackMIDICommand* loadCommand = new LoadMultiTrackMIDICommand(_mainWindow, filePath);
        _mainWindow->app()->undoStack().push(loadCommand);

        QFile::remove(filePath);

        _claudeTextTimer.stop();
        _claudeMovie->stop();
        ui->progressIconLabel->hide();
        ui->progressTextLabel->hide();
    });

    QStringList instruments;
    for (int i = 0; i < ui->instrumentsListWidget->count(); ++i) {
        if (QListWidgetItem *item = ui->instrumentsListWidget->item(i)) {
            instruments.append(item->text());
        }
    }

    SongGenerationArgs args = {
        ui->genreComboBox->currentText(),
        ui->octavesComboBox->currentText(),
        instruments,
        ui->barsSpinBox->value(),
        ui->tempoSpinBox->value()
    };

    _claudeTextAnimator->reset();
    ui->progressIconLabel->show();
    ui->progressTextLabel->show();
    _claudeMovie->start();
    _claudeTextTimer.start(1000/60);
    worker->generate_song(args);
}

SongGenerationWorker::SongGenerationWorker(QObject *parent)
    : QThread(parent) {

}

void SongGenerationWorker::generate_song(const SongGenerationArgs &args) {
    _genre = args.genre;
    _octaves = args.octaves;
    _instruments = args.instruments;
    _bars = args.bars;
    _tempo = args.tempo;

    start();
}

void SongGenerationWorker::generate_and_download_song() const {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    download_file(apiKey, generate_file(apiKey));
}

QString SongGenerationWorker::extract_file_id(const Json::Value& message) {
    const Json::Value& contentArray = message["content"];

    for (const auto& block : contentArray) {
        if (block["type"].asString() == "bash_code_execution_tool_result") {
            const Json::Value& innerContent = block["content"];
            if (innerContent["type"].asString() == "bash_code_execution_result" &&
                innerContent["content"].isArray()) {
                for (const auto& outputItem : innerContent["content"]) {
                    if (outputItem.isMember("file_id")) {
                        return QString::fromStdString(outputItem["file_id"].asString());
                    }
                }
            }
        }
    }

    return "";
}

QString SongGenerationWorker::generate_file(const QString& apiKey) const {
    QFile promptFile(":/prompts/makesong.txt");

    if (!promptFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
       throw std::runtime_error("Could not open file for reading.");
    }

    QTextStream in(&promptFile);
    QString prompt = in.readAll();

    prompt = prompt.replace("$GENRE", _genre)
        .replace("$OCTAVES", _octaves)
        .replace("$INSTRUMENTS", _instruments.join(", "))
        .replace("$BARS", QString::number(_bars))
        .replace("$TEMPO", QString::number(_tempo))
        .replace("\n", " ");

    std::string promptString = prompt.toStdString();

    Json::Value payload;
    payload["model"] = "claude-opus-5-5";
    payload["max_tokens"] = 8192;

    Json::Value userMessage;
    userMessage["role"] = "user";
    userMessage["content"] = promptString.c_str();
    payload["messages"].append(userMessage);

    Json::Value codeExecTool;
    codeExecTool["type"] = "code_execution_20260521";
    codeExecTool["name"] = "code_execution";
    payload["tools"].append(codeExecTool);

    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    std::string requestBody = Json::writeString(writer, payload);

    std::list<std::string> baseHeaders = {
        "x-api-key: " + apiKey.toStdString(),
        "anthropic-version: 2026-10-21"
    };

    std::list<std::string> postHeaders = baseHeaders;
    postHeaders.push_back("content-type: application/json");

    curlpp::Easy request;
    std::stringstream responseStream;

    request.setOpt(new curlpp::options::Url("https://api.anthropic.com/v1/messages"));
    request.setOpt(new curlpp::options::HttpHeader(postHeaders));
    request.setOpt(new curlpp::options::PostFields(requestBody));
    request.setOpt(new curlpp::options::PostFieldSize(static_cast<long>(requestBody.size())));
    request.setOpt(new curlpp::options::WriteStream(&responseStream));

    qDebug() << prompt;

    request.perform();

    Json::Value response;

    qDebug() << responseStream.str();

    responseStream >> response;

    return extract_file_id(response);
}

void SongGenerationWorker::download_file(const QString& apiKey, const QString& fileId) {
    std::string downloadUrl = "https://api.anthropic.com/v1/files/" + fileId.toStdString() + "/content";
    std::ofstream outFile(QDir::temp().absoluteFilePath("song.mid").toStdString(), std::ios::binary);

    std::list<std::string> baseHeaders = {
        "x-api-key: " + apiKey.toStdString(),
        "anthropic-version: 2026-10-21"
    };

    curlpp::Easy request;

    request.setOpt(new curlpp::options::Url(downloadUrl));
    request.setOpt(new curlpp::options::HttpHeader(baseHeaders));
    request.setOpt(new curlpp::options::WriteStream(&outFile));

    request.perform();

    outFile.close();
}
