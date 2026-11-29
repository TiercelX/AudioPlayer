#include "audioutils.h"
#include "linuxalsaaudioplayer.h"
#include "playbacksourceservice.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QSocketNotifier>
#include <QTextStream>
#include <QtConcurrentRun>

#include <cerrno>
#include <cstdio>
#include <limits>
#include <unistd.h>

namespace {

using PlaybackState = AudioPlayerBackend::PlaybackState;

class TerminalPlayer final : public QObject
{
public:
    TerminalPlayer()
        : m_input(STDIN_FILENO, QSocketNotifier::Read)
    {
        m_player.setExclusiveModeEnabled(false);
        connect(&m_input, &QSocketNotifier::activated, this, [this] { readInput(); });
        connect(&m_player, &AudioPlayerBackend::positionChanged, this,
                [this](qint64 positionMs) { m_positionMs = positionMs; });
        connect(&m_player, &AudioPlayerBackend::playbackStateChanged, this,
                [this](PlaybackState state) {
                    if (state == PlaybackState::Playing) {
                        m_player.setVolume(m_volume / 100.0);
                    }
                    m_out << AudioUtils::playbackStateName(state) << Qt::endl;
                });
        connect(&m_player, &AudioPlayerBackend::finished, this, [this] {
            m_positionMs = m_durationMs;
            m_out << "Finished" << Qt::endl;
            exitIfIdle();
        });
        connect(&m_player, &AudioPlayerBackend::errorOccurred, this,
                [this](AudioPlayerBackend::PlaybackError, const QString &message) {
                    error(message);
                    exitIfIdle();
                });
    }

    void start(const QString &source)
    {
        if (m_interactive) {
            showHelp();
        }
        if (!source.isEmpty()) {
            openSource(source);
        }
        showPrompt();
    }

private:
    void showPrompt()
    {
        if (m_interactive && !m_opening && !m_inputClosed) {
            m_out << "> " << Qt::flush;
        }
    }

    void showHelp()
    {
        m_out << "AudioPlayer | Linux terminal\n"
                 "open <path>     Open and play a local file\n"
                 "play / pause    Resume or pause playback\n"
                 "seek <sec>      Jump to a position in seconds\n"
                 "volume <0-100>  Set volume\n"
                 "stop / status   Stop playback or show track progress\n"
                 "help / quit     Show commands or exit" << Qt::endl;
    }

    void error(const QString &message)
    {
        m_failed = true;
        m_err << "Error: " << message << Qt::endl;
    }

    void exitIfIdle()
    {
        if (m_inputClosed && !m_opening && m_player.playbackState() == PlaybackState::Stopped) {
            QCoreApplication::exit(m_failed ? 1 : 0);
        }
    }

    void readInput()
    {
        char chunk[4096];
        const ssize_t count = ::read(STDIN_FILENO, chunk, sizeof(chunk));
        if (count < 0 && (errno == EINTR || errno == EAGAIN)) {
            return;
        }
        if (count <= 0) {
            m_input.setEnabled(false);
            if (count < 0) {
                error(QStringLiteral("Unable to read terminal input."));
            }
            if (!m_pendingInput.isEmpty()) {
                execute(QString::fromUtf8(m_pendingInput).trimmed());
                m_pendingInput.clear();
            }
            m_inputClosed = true;
            if (m_player.playbackState() == PlaybackState::Paused) {
                m_player.stop();
            }
            exitIfIdle();
            return;
        }

        m_pendingInput.append(chunk, count);
        qsizetype end = m_pendingInput.indexOf('\n');
        while (end >= 0) {
            const QString line = QString::fromUtf8(m_pendingInput.constData(), end).trimmed();
            m_pendingInput.remove(0, end + 1);
            if (!execute(line)) {
                return;
            }
            showPrompt();
            end = m_pendingInput.indexOf('\n');
        }
    }

    bool execute(const QString &line)
    {
        const qsizetype separator = line.indexOf(QLatin1Char(' '));
        const QString command = line.left(separator);
        const QString argument = separator < 0 ? QString() : line.mid(separator + 1).trimmed();

        if (command == QStringLiteral("quit") || command == QStringLiteral("exit")) {
            m_input.setEnabled(false);
            m_player.stop();
            QCoreApplication::exit(m_failed ? 1 : 0);
            return false;
        }
        if (command == QStringLiteral("open")) {
            openSource(argument);
        } else if (command == QStringLiteral("play")) {
            if (m_player.source().isEmpty()) {
                error(QStringLiteral("Open an audio file first."));
            } else if (m_player.playbackState() != PlaybackState::Playing) {
                m_failed = false;
                m_player.play();
            }
        } else if (command == QStringLiteral("pause")) {
            m_player.pause();
        } else if (command == QStringLiteral("stop")) {
            ++m_requestId;
            m_opening = false;
            m_player.stop();
            m_positionMs = 0;
        } else if (command == QStringLiteral("seek")) {
            bool valid = false;
            const double seconds = argument.toDouble(&valid);
            if (!valid || !(seconds >= 0 && seconds < std::numeric_limits<qint64>::max() / 1000.0)) {
                error(QStringLiteral("Use seek <nonnegative seconds>."));
            } else if (m_player.source().isEmpty()) {
                error(QStringLiteral("Open an audio file first."));
            } else {
                const qint64 target = static_cast<qint64>(seconds * 1000.0);
                m_player.seek(m_durationMs > 0 ? qMin(target, m_durationMs) : target);
            }
        } else if (command == QStringLiteral("volume")) {
            bool valid = false;
            const int volume = argument.toInt(&valid);
            if (!valid || volume < 0 || volume > 100) {
                error(QStringLiteral("Use volume <0-100>."));
            } else {
                m_volume = volume;
                m_player.setVolume(volume / 100.0);
                m_out << "Volume " << volume << "%" << Qt::endl;
            }
        } else if (command == QStringLiteral("status")) {
            m_out << AudioUtils::playbackStateName(m_player.playbackState()) << " | "
                  << (m_sourceName.isEmpty() ? QStringLiteral("No track") : m_sourceName) << " | "
                  << QString::number(m_positionMs / 1000.0, 'f', 1) << " s / ";
            if (m_durationMs > 0) {
                m_out << QString::number(m_durationMs / 1000.0, 'f', 1) << " s";
            } else {
                m_out << "?";
            }
            m_out << " | Volume " << m_volume << "%" << Qt::endl;
        } else if (command == QStringLiteral("help")) {
            showHelp();
        } else if (!command.isEmpty()) {
            error(QStringLiteral("Unknown command. Type help."));
        }
        return true;
    }

    void openSource(const QString &path)
    {
        const QFileInfo file(path);
        if (path.isEmpty() || !file.isFile() || !file.isReadable()) {
            error(path.isEmpty() ? QStringLiteral("Use open <path>.")
                                 : QStringLiteral("Cannot read file: %1").arg(path));
            return;
        }

        const quint64 request = ++m_requestId;
        m_opening = true;
        m_out << "Opening " << file.fileName() << Qt::endl;
        auto *watcher = new QFutureWatcher<PlaybackSourceResolution>(this);
        connect(watcher, &QFutureWatcher<PlaybackSourceResolution>::finished, this,
                [this, watcher, request, name = file.fileName()] {
                    const auto source = watcher->result();
                    watcher->deleteLater();
                    if (request != m_requestId) {
                        return;
                    }
                    m_opening = false;
                    if (source.sourceInfo.codecName.isEmpty()) {
                        error(QStringLiteral("No readable audio stream: %1").arg(name));
                        showPrompt();
                        exitIfIdle();
                        return;
                    }
                    m_player.stop();
                    m_positionMs = 0;
                    m_durationMs = source.durationMs;
                    m_sourceName = name;
                    m_failed = false;
                    const auto &info = source.sourceInfo;
                    m_player.setSource(source.playbackPath, info.channelCount, info.sampleRateValue,
                                       info.bitDepthValue, info.codecName);
                    m_out << "Loaded " << name << " | " << info.codecName << " | "
                          << info.sampleRateValue << " Hz | " << info.channelCount << " channels" << Qt::endl;
                    m_player.play();
                    showPrompt();
                    exitIfIdle();
                });
        watcher->setFuture(QtConcurrent::run([filePath = file.absoluteFilePath()] {
            PlaybackSourceService service;
            const auto info = service.probeSourceInfo(filePath);
            return service.resolveForPlayback(filePath, info, AudioPlaybackPlan::SourceMode::OriginalFile);
        }));
    }

    LinuxAlsaAudioPlayer m_player;
    QSocketNotifier m_input;
    QTextStream m_out{stdout};
    QTextStream m_err{stderr};
    QByteArray m_pendingInput;
    QString m_sourceName;
    qint64 m_positionMs = 0;
    qint64 m_durationMs = 0;
    quint64 m_requestId = 0;
    int m_volume = 100;
    bool m_opening = false;
    bool m_inputClosed = false;
    bool m_failed = false;
    const bool m_interactive = ::isatty(STDIN_FILENO);
};

} // namespace

int runTerminalPlayer(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("AudioPlayer"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Linux terminal audio player"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(QCommandLineOption(QStringLiteral("cli"), QStringLiteral("Open the terminal player.")));
    parser.addPositionalArgument(QStringLiteral("source"), QStringLiteral("Optional local audio file."), QStringLiteral("[source]"));
    parser.process(app);
    const QStringList sources = parser.positionalArguments();
    if (sources.size() > 1) {
        QTextStream(stderr) << "Specify one audio file." << Qt::endl;
        parser.showHelp(2);
    }

    TerminalPlayer player;
    player.start(sources.value(0));
    return app.exec();
}
