#include "project.h"

#include "formats/bson.h"

Project::PlayMode Project::playMode() const
{
    return _playMode;
}

void Project::setPlayMode(const PlayMode mode)
{
    _playMode = mode;
}

Project::Project()
    : _frontPattern(0)
    , _playMode(PATTERN)
    , _playlist(this)
    , _tempo(120)
    , _beatsPerBar(4)
    , _lfoMode(0)
    , _ssgEnvelopeFreq(0)
    , _ssgNoiseFreq(0)
    , _opllType(OPLL::Type::STANDARD)
    , _showInfoOnOpen(false)
{

}

Project::~Project()
{
    for (Pattern* p : _patterns) {
        delete p;
    }
}

int Project::channelCount() const
{
    return _channels.size();
}

Channel& Project::getChannel(const int idx)
{
    return _channels[idx];
}

const Channel& Project::getChannel(const int idx) const
{
    return _channels[idx];
}

void Project::removeChannel(const int index)
{
    for (Pattern* pat : _patterns) {
        pat->removeChannel(index);
    }

    _channels.removeAt(index);
}

void Project::moveChannelUp(const int idx)
{
    if (idx != 0) {
        swapChannels(idx, idx-1);
    }
}

void Project::moveChannelDown(const int idx)
{
    if (idx != _channels.size()-1) {
        swapChannels(idx, idx+1);
    }
}

void Project::movePatternUp(const int idx)
{
    if (idx != 0) {
        swapPatterns(idx, idx-1);
        for (Playlist::Item* item : _playlist.items()) {
            if (item->pattern() == idx) {
                item->setRow(idx - 1);
            }
        }
    }
}

void Project::movePatternDown(const int idx)
{
    if (idx != _patterns.size()-1) {
        swapPatterns(idx, idx+1);
        for (Playlist::Item* item : _playlist.items()) {
            if (item->pattern() == idx) {
                item->setRow(idx + 1);
            }
        }
    }
}

void Project::insertPattern(const int idx, Pattern* pattern)
{
    if (idx != _patterns.size()-1) {
        _patterns.insert(idx, pattern ? pattern : new Pattern);
        for (Playlist::Item* item : _playlist.items()) {
            if (item->pattern() >= idx) {
                item->setRow(item->pattern() + 1);
            }
        }
    }

    if (_frontPattern == idx) {
        _frontPattern++;
    }
}

QList<Playlist::Item*> Project::deletePattern(const int idx)
{
    if (_patterns.size() > 1) {
        delete _patterns[idx];
        _patterns.removeAt(idx);

        QList<Playlist::Item*> toRemove;
        for (Playlist::Item* item : _playlist.items()) {
            if (item->pattern() == idx) {
                toRemove.append(item);
            }
            if (item->pattern() > idx) {
                item->setRow(item->pattern() - 1);
            }
        }

        _playlist.removeItems(toRemove);

        return toRemove;
    }

    return QList<Playlist::Item*>();
}

Pattern& Project::getPattern(const int idx)
{
    if (idx >= _patterns.size()) {
        for (int i = _patterns.size(); i <= idx; i++) {
            _patterns.append(new Pattern);
        }
    }

    return *_patterns[idx];
}

const Pattern& Project::getPattern(const int idx) const
{
    return *_patterns[idx];
}

int Project::frontPattern() const
{
    return _frontPattern;
}

void Project::setFrontPattern(const int idx)
{
    _frontPattern = idx;
}

Pattern& Project::getFrontPattern()
{
    return getPattern(_frontPattern);
}

const Pattern& Project::getFrontPattern() const
{
    return getPattern(_frontPattern);
}

int Project::getPatternBarLength(const int idx) const
{
    return getPatternBarLength(getPattern(idx));
}

int Project::getPatternBarLength(const Pattern& pattern) const
{
    return qCeil(pattern.getLength() / _beatsPerBar) * _beatsPerBar;
}

Playlist& Project::playlist()
{
    return _playlist;
}

const Playlist& Project::playlist() const
{
    return _playlist;
}

float Project::getLength() const
{
    return _playlist.getLength();
}

int Project::tempo() const
{
    return _tempo;
}

void Project::setTempo(const int tempo)
{
    _tempo = tempo;
}

int Project::beatsPerBar() const
{
    return _beatsPerBar;
}

void Project::setBeatsPerBar(const int beats)
{
    _beatsPerBar = beats;
}

int Project::lfoMode() const
{
    return _lfoMode;
}

void Project::setLFOMode(const int mode)
{
    _lfoMode = mode;
}

const SSGEnvelopeSettings& Project::ssgEnvelopeShape() const
{
    return _ssgEnvelopeSettings;
}

SSGEnvelopeSettings& Project::ssgEnvelopeShape()
{
    return _ssgEnvelopeSettings;
}

void Project::setSSGEnvelopeSettings(const SSGEnvelopeSettings& settings)
{
    _ssgEnvelopeSettings = settings;
}

int Project::ssgEnvelopeFrequency() const
{
    return _ssgEnvelopeFreq;
}

void Project::setSSGEnvelopeFrequency(const int freq)
{
    _ssgEnvelopeFreq = freq;
}

int Project::ssgNoiseFrequency() const
{
    return _ssgNoiseFreq;
}

void Project::setSSGNoiseFrequency(const int freq)
{
    _ssgNoiseFreq = freq;
}

const QList<Pattern*>& Project::patterns() const
{
    return _patterns;
}

const QList<Channel>& Project::channels() const
{
    return _channels;
}

void Project::addChannel()
{
    _channels.append(Channel(QString("Channel %1").arg(_channels.size()+1)));
}

void Project::addChannel(const int index, const Channel& channel)
{
    _channels.insert(index, channel);
}

int Project::indexOfChannel(const Channel& channel)
{
    for (int i = 0; i < _channels.size(); i++) {
        if (&channel == &_channels[i]) {
            return i;
        }
    }

    return -1;
}

bool Project::hasPCM() const
{
    for (const Channel& channel : _channels) {
        if (channel.type() == Channel::Type::PCM) {
            return true;
        }
    }
    return false;
}

Project& Project::operator=(Project& other) {
    _path = other._path;
    _channels.clear();
    qDebug() << other.patterns().first()->tracks().size();
    for (Channel& channel : other._channels) {
        _channels.append(Channel(channel));
    }
    _patterns.clear();
    for (Pattern* pattern : other._patterns) {
        _patterns.append(new Pattern(*pattern));
    }
    _frontPattern = other._frontPattern;
    _playMode = other._playMode;

    _playlist = other._playlist;
    _playlist._project = this;
    for (Playlist::Item* item : _playlist._items) {
        item->_project = this;
    }

    _tempo = other._tempo;
    _beatsPerBar = other._beatsPerBar;

    _lfoMode = other._lfoMode;
    _ssgEnvelopeSettings = other._ssgEnvelopeSettings;
    _ssgEnvelopeFreq = other._ssgEnvelopeFreq;
    _ssgNoiseFreq = other._ssgNoiseFreq;
    _userTone = other._userTone;
    _opllType = other._opllType;
    _pcmFile = other._pcmFile;

    _info = other._info;
    _showInfoOnOpen = other._showInfoOnOpen;

    return *this;
}

Project& Project::operator=(Project&& other)
{
    _path = other._path;
    _channels.clear();
    for (Channel& channel : other._channels) {
        _channels.append(Channel(channel));
    }
    _patterns.clear();
    for (Pattern* pattern : other._patterns) {
        _patterns.append(new Pattern(*pattern));
    }
    _frontPattern = other._frontPattern;
    _playMode = other._playMode;

    _playlist = other._playlist;
    _playlist._project = this;
    for (Playlist::Item* item : _playlist._items) {
        item->_project = this;
    }

    _tempo = other._tempo;
    _beatsPerBar = other._beatsPerBar;

    _lfoMode = other._lfoMode;
    _ssgEnvelopeSettings = other._ssgEnvelopeSettings;
    _ssgEnvelopeFreq = other._ssgEnvelopeFreq;
    _ssgNoiseFreq = other._ssgNoiseFreq;
    _userTone = other._userTone;
    _opllType = other._opllType;
    _pcmFile = other._pcmFile;

    _info = other._info;
    _showInfoOnOpen = other._showInfoOnOpen;

    return *this;
}

Project::Project(Project& other) {
    _path = other._path;
    _channels.clear();
    for (Channel& channel : other._channels) {
        _channels.append(Channel(channel));
    }
    _patterns.clear();
    for (Pattern* pattern : other._patterns) {
        _patterns.append(new Pattern(*pattern));
    }
    _frontPattern = other._frontPattern;
    _playMode = other._playMode;

    _playlist = other._playlist;
    _playlist._project = this;
    for (Playlist::Item* item : _playlist._items) {
        item->_project = this;
    }

    _tempo = other._tempo;
    _beatsPerBar = other._beatsPerBar;

    _lfoMode = other._lfoMode;
    _ssgEnvelopeSettings = other._ssgEnvelopeSettings;
    _ssgEnvelopeFreq = other._ssgEnvelopeFreq;
    _ssgNoiseFreq = other._ssgNoiseFreq;
    _userTone = other._userTone;
    _opllType = other._opllType;
    _pcmFile = other._pcmFile;

    _info = other._info;
    _showInfoOnOpen = other._showInfoOnOpen;
}

Project::Project(Project&& other)
{
    _path = other._path;
    _channels.clear();
    for (Channel& channel : other._channels) {
        _channels.append(Channel(channel));
    }
    _patterns.clear();
    for (Pattern* pattern : other._patterns) {
        _patterns.append(new Pattern(*pattern));
    }
    _frontPattern = other._frontPattern;
    _playMode = other._playMode;

    _playlist = other._playlist;
    _playlist._project = this;
    for (Playlist::Item* item : _playlist._items) {
        item->_project = this;
    }

    _tempo = other._tempo;
    _beatsPerBar = other._beatsPerBar;

    _lfoMode = other._lfoMode;
    _ssgEnvelopeSettings = other._ssgEnvelopeSettings;
    _ssgEnvelopeFreq = other._ssgEnvelopeFreq;
    _ssgNoiseFreq = other._ssgNoiseFreq;
    _userTone = other._userTone;
    _opllType = other._opllType;
    _pcmFile = other._pcmFile;

    _info = other._info;
    _showInfoOnOpen = other._showInfoOnOpen;
}

Project::Info& Project::info()
{
    return _info;
}

bool Project::showInfoOnOpen() const
{
    return _showInfoOnOpen;
}

void Project::showInfoOnOpen(const bool on)
{
    _showInfoOnOpen = on;
}

const Project::Info& Project::info() const
{
    return _info;
}

OPLSettings& Project::userTone()
{
    return _userTone;
}

const OPLSettings& Project::userTone() const
{
    return _userTone;
}

OPLL::Type Project::opllType() const
{
    return _opllType;
}

void Project::setOpllType(const OPLL::Type type)
{
    _opllType = type;
}

QString Project::pcmFile() const
{
    return resolve(_pcmFile);
}

void Project::setPCMFile(const QString& path)
{
    QFileInfo pathInfo = QFileInfo(path);
    if (QFileInfo(_path).absoluteDir() == pathInfo.absoluteDir())
    {
        _pcmFile = pathInfo.fileName();
    } else {
        _pcmFile = path;
    }
}

bool Project::usesOPN() const
{
    for (int i = 0; i < _channels.size(); i++) {
        if (_channels[i].type() == Channel::Type::FM) {
            return true;
        }
    }

    return false;
}

bool Project::usesSSG() const
{
    for (int i = 0; i < _channels.size(); i++) {
        if (_channels[i].type() == Channel::Type::SSG) {
            return true;
        }
    }

    return false;
}

bool Project::usesOPL() const
{
    for (int i = 0; i < _channels.size(); i++) {
        if (_channels[i].type() == Channel::Type::MELODY || _channels[i].type() == Channel::Type::RHYTHM) {
            return true;
        }
    }

    return false;
}

bool Project::usesRhythm() const
{
    for (int i = 0; i < _channels.size(); i++) {
        if (_channels[i].type() == Channel::Type::RHYTHM) {
            return true;
        }
    }

    return false;
}

const QString& Project::path() const
{
    return _path;
}

void Project::setPath(const QString& path)
{
    _path = path;
}

QString Project::resolve(const QString& path) const
{
    if (path.isEmpty()) return path;

    QFileInfo fileInfo(path);

    if (fileInfo.isRelative()) {
        QDir parent(QFileInfo(_path).absolutePath());

        return parent.absoluteFilePath(path);
    }

    return path;
}

void Project::swapChannels(const int idxa, const int idxb)
{
    for (Pattern* pat : _patterns) {
        pat->swapChannels(idxa, idxb);
    }

    _channels.swapItemsAt(idxa, idxb);
}

void Project::swapPatterns(const int idxa, const int idxb)
{
    _patterns.swapItemsAt(idxa, idxb);

    if (_frontPattern == idxa) {
        _frontPattern = idxb;
    } else if (_frontPattern == idxb) {
        _frontPattern = idxa;
    }
}

Project::Info::Info()
    : _releaseDate(QDate::currentDate())
{

}

const QString& Project::Info::title() const
{
    return _title;
}

const QString& Project::Info::game() const
{
    return _game;
}

const QString& Project::Info::author() const
{
    return _author;
}

const QDate& Project::Info::releaseDate() const
{
    return _releaseDate;
}

const QString& Project::Info::notes() const
{
    return _notes;
}

void Project::Info::setTitle(const QString& title)
{
    _title = title;
}

void Project::Info::setGame(const QString& game)
{
    _game = game;
}

void Project::Info::setAuthor(const QString& author)
{
    _author = author;
}

void Project::Info::setReleaseDate(const QDate& date)
{
    _releaseDate = date;
}

void Project::Info::setNotes(const QString& notes)
{
    _notes = notes;
}
