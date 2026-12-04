#ifndef PROGRESSWORDANIMATOR_H
#define PROGRESSWORDANIMATOR_H

#include <QColor>
#include <QElapsedTimer>
#include <QLabel>
#include <QString>
#include <QStringList>

// Animates a QLabel like the "in progress" line in Claude Code: a pulsing star
// followed by a randomly chosen verb, replaced every few seconds, which either has a highlight sweeping
// across it or glows as a whole, depending on the mode.
class ProgressWordAnimator
{
public:
    explicit ProgressWordAnimator(QLabel* label);

    // Picks a new word and restarts the animation. Call when a new task begins.
    void reset();

    // Redraws the label. The animation follows elapsed time, so any call rate
    // gives the same speed; 50 ms or so keeps it smooth.
    void update();

private:
    // Claude Code picks the mode from what the model is doing. We get no progress
    // from the request, so the modes simply take turns.
    enum class Mode {
        Requesting, // Fast sweep, left to right
        Responding, // Slow sweep, right to left
        ToolUse     // The whole word glows and fades
    };

    static constexpr int WordDurationMs = 4000;
    static constexpr int RequestingDurationMs = 2000;
    static constexpr int RespondingDurationMs = 6000;
    static constexpr int ToolUseDurationMs = 6000;
    static constexpr int RequestingStepMs = 50;
    static constexpr int RespondingStepMs = 200;
    static constexpr int FrameMs = 100;
    static constexpr int GlowPeriodMs = 2000;
    static constexpr int GlowLevels = 8;
    static constexpr int ShimmerMargin = 10;
    static constexpr int StarPeriodMs = 2000;

    static const QStringList Words;
    static const QStringList StarFrames;
    static const QColor TextColor;
    static const QColor ShimmerColor;

    Mode mode(qint64 time) const;
    QString star(qint64 time) const;
    int starWidth() const;
    void setLine(qint64 time, const QString& word);
    void pickWord();

    QLabel* _label;
    QString _message;
    QElapsedTimer _elapsed;
    QElapsedTimer _wordElapsed;
};

#endif // PROGRESSWORDANIMATOR_H
