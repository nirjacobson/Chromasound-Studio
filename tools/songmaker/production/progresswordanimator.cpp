#include "progresswordanimator.h"

#include <QRandomGenerator>
#include <QtMath>

namespace {
QString span(const QString& text, const QColor& color) {
    return QStringLiteral("<span style=\"color:%1\">%2</span>").arg(color.name(), text.toHtmlEscaped());
}
}

const QStringList ProgressWordAnimator::Words = {
    QStringLiteral("Accomplishing"), QStringLiteral("Actioning"), QStringLiteral("Actualizing"),
    QStringLiteral("Architecting"), QStringLiteral("Baking"), QStringLiteral("Beaming"),
    QStringLiteral("Beboppin'"), QStringLiteral("Befuddling"), QStringLiteral("Billowing"),
    QStringLiteral("Blanching"), QStringLiteral("Bloviating"), QStringLiteral("Boogieing"),
    QStringLiteral("Boondoggling"), QStringLiteral("Booping"), QStringLiteral("Bootstrapping"),
    QStringLiteral("Brewing"), QStringLiteral("Bunning"), QStringLiteral("Burrowing"),
    QStringLiteral("Calculating"), QStringLiteral("Caramelizing"), QStringLiteral("Cascading"),
    QStringLiteral("Catapulting"), QStringLiteral("Cerebrating"), QStringLiteral("Channeling"),
    QStringLiteral("Choreographing"), QStringLiteral("Churning"), QStringLiteral("Clauding"),
    QStringLiteral("Coalescing"), QStringLiteral("Cogitating"), QStringLiteral("Combobulating"),
    QStringLiteral("Composing"), QStringLiteral("Computing"), QStringLiteral("Concocting"),
    QStringLiteral("Considering"), QStringLiteral("Contemplating"), QStringLiteral("Cooking"),
    QStringLiteral("Crafting"), QStringLiteral("Creating"), QStringLiteral("Crunching"),
    QStringLiteral("Crystallizing"), QStringLiteral("Cultivating"), QStringLiteral("Deciphering"),
    QStringLiteral("Deliberating"), QStringLiteral("Determining"), QStringLiteral("Dilly-dallying"),
    QStringLiteral("Discombobulating"), QStringLiteral("Doing"), QStringLiteral("Doodling"),
    QStringLiteral("Drizzling"), QStringLiteral("Ebbing"), QStringLiteral("Effecting"),
    QStringLiteral("Elucidating"), QStringLiteral("Embellishing"), QStringLiteral("Enchanting"),
    QStringLiteral("Envisioning"), QStringLiteral("Fermenting"), QStringLiteral("Fiddle-faddling"),
    QStringLiteral("Finagling"), QStringLiteral("Flambéing"), QStringLiteral("Flibbertigibbeting"),
    QStringLiteral("Flowing"), QStringLiteral("Flummoxing"), QStringLiteral("Fluttering"),
    QStringLiteral("Forging"), QStringLiteral("Forming"), QStringLiteral("Frolicking"),
    QStringLiteral("Frosting"), QStringLiteral("Gallivanting"), QStringLiteral("Galloping"),
    QStringLiteral("Garnishing"), QStringLiteral("Generating"), QStringLiteral("Gesticulating"),
    QStringLiteral("Germinating"), QStringLiteral("Gitifying"), QStringLiteral("Grooving"),
    QStringLiteral("Gusting"), QStringLiteral("Harmonizing"), QStringLiteral("Hashing"),
    QStringLiteral("Hatching"), QStringLiteral("Herding"), QStringLiteral("Honking"),
    QStringLiteral("Hullaballooing"), QStringLiteral("Hyperspacing"), QStringLiteral("Ideating"),
    QStringLiteral("Imagining"), QStringLiteral("Improvising"), QStringLiteral("Incubating"),
    QStringLiteral("Inferring"), QStringLiteral("Infusing"), QStringLiteral("Ionizing"),
    QStringLiteral("Jitterbugging"), QStringLiteral("Julienning"), QStringLiteral("Kerfuffling"),
    QStringLiteral("Kneading"), QStringLiteral("Leavening"), QStringLiteral("Levitating"),
    QStringLiteral("Lollygagging"), QStringLiteral("Manifesting"), QStringLiteral("Marinating"),
    QStringLiteral("Meandering"), QStringLiteral("Metamorphosing"), QStringLiteral("Misting"),
    QStringLiteral("Moonwalking"), QStringLiteral("Moseying"), QStringLiteral("Mulling"),
    QStringLiteral("Mustering"), QStringLiteral("Nebulizing"), QStringLiteral("Nesting"),
    QStringLiteral("Newspapering"), QStringLiteral("Noodling"), QStringLiteral("Nucleating"),
    QStringLiteral("Onioning"), QStringLiteral("Orbiting"), QStringLiteral("Orchestrating"),
    QStringLiteral("Osmosing"), QStringLiteral("Perambulating"), QStringLiteral("Percolating"),
    QStringLiteral("Perusing"), QStringLiteral("Philosophizing"), QStringLiteral("Photosynthesizing"),
    QStringLiteral("Polishing"), QStringLiteral("Pollinating"), QStringLiteral("Pondering"),
    QStringLiteral("Pontificating"), QStringLiteral("Pouncing"), QStringLiteral("Precipitating"),
    QStringLiteral("Prestidigitating"), QStringLiteral("Processing"), QStringLiteral("Proofing"),
    QStringLiteral("Propagating"), QStringLiteral("Puttering"), QStringLiteral("Puzzling"),
    QStringLiteral("Quantumizing"), QStringLiteral("Razzle-dazzling"), QStringLiteral("Razzmatazzing"),
    QStringLiteral("Recombobulating"), QStringLiteral("Reticulating"), QStringLiteral("Roosting"),
    QStringLiteral("Ruminating"), QStringLiteral("Sautéing"), QStringLiteral("Scampering"),
    QStringLiteral("Schlepping"), QStringLiteral("Scurrying"), QStringLiteral("Seasoning"),
    QStringLiteral("Shenaniganing"), QStringLiteral("Shimmying"), QStringLiteral("Simmering"),
    QStringLiteral("Skedaddling"), QStringLiteral("Sketching"), QStringLiteral("Slithering"),
    QStringLiteral("Smooshing"), QStringLiteral("Sock-hopping"), QStringLiteral("Spelunking"),
    QStringLiteral("Spinning"), QStringLiteral("Sprouting"), QStringLiteral("Stewing"),
    QStringLiteral("Sublimating"), QStringLiteral("Swirling"), QStringLiteral("Swooping"),
    QStringLiteral("Symbioting"), QStringLiteral("Synthesizing"), QStringLiteral("Tempering"),
    QStringLiteral("Thinking"), QStringLiteral("Thundering"), QStringLiteral("Tinkering"),
    QStringLiteral("Tomfoolering"), QStringLiteral("Topsy-turvying"), QStringLiteral("Transfiguring"),
    QStringLiteral("Transmogrifying"), QStringLiteral("Transmuting"), QStringLiteral("Twisting"),
    QStringLiteral("Undulating"), QStringLiteral("Unfurling"), QStringLiteral("Unraveling"),
    QStringLiteral("Vibing"), QStringLiteral("Waddling"), QStringLiteral("Wandering"),
    QStringLiteral("Warping"), QStringLiteral("Whatchamacalliting"), QStringLiteral("Whirlpooling"),
    QStringLiteral("Whirring"), QStringLiteral("Whisking"), QStringLiteral("Wibbling"),
    QStringLiteral("Working"), QStringLiteral("Wrangling"), QStringLiteral("Zesting"),
    QStringLiteral("Zigzagging")
};

// A dot growing into a star; following a cosine through them makes it pulse
const QStringList ProgressWordAnimator::StarFrames = {
    QStringLiteral("\u00B7"), QStringLiteral("\u2722"), QStringLiteral("*"),
    QStringLiteral("\u2736"), QStringLiteral("\u273B"), QStringLiteral("\u273D")
};

const QColor ProgressWordAnimator::TextColor(215, 119, 87);
const QColor ProgressWordAnimator::ShimmerColor(235, 159, 127);

ProgressWordAnimator::ProgressWordAnimator(QLabel* label)
    : _label(label)
{
    _label->setTextFormat(Qt::RichText);
    reset();
}

void ProgressWordAnimator::reset()
{
    pickWord();
    _elapsed.start();
    update();
}

void ProgressWordAnimator::update()
{
    if (_wordElapsed.hasExpired(WordDurationMs)) {
        pickWord();
    }

    const qint64 time = _elapsed.elapsed();
    const Mode currentMode = mode(time);
    const int length = _message.size();

    if (currentMode == Mode::ToolUse) {
        // A sine wave, redrawn in frames and rounded to a few brightness levels
        const qint64 frameTime = time / FrameMs * FrameMs;
        const double wave = (qSin(frameTime * M_PI * 2 / GlowPeriodMs) + 1) / 2;
        const double glow = static_cast<double>(qRound(wave * GlowLevels)) / GlowLevels;

        const auto blend = [glow](int from, int to) {
            return qRound(from + (to - from) * glow);
        };
        const QColor color(blend(TextColor.red(), ShimmerColor.red()),
                           blend(TextColor.green(), ShimmerColor.green()),
                           blend(TextColor.blue(), ShimmerColor.blue()));

        setLine(time, span(_message, color));
        return;
    }

    // The three character highlight moves one character per step, and spends
    // some steps off screen before coming around again.
    const bool requesting = currentMode == Mode::Requesting;
    const qint64 step = time / (requesting ? RequestingStepMs : RespondingStepMs);
    const int position = static_cast<int>(step % (length + 2 * ShimmerMargin));
    const int center = requesting ? position - ShimmerMargin : length + ShimmerMargin - position;

    const int start = qBound(0, center - 1, length);
    const int end = qBound(0, center + 2, length);

    setLine(time, span(_message.left(start), TextColor)
                  + span(_message.mid(start, end - start), ShimmerColor)
                  + span(_message.mid(end), TextColor));
}

ProgressWordAnimator::Mode ProgressWordAnimator::mode(qint64 time) const
{
    const qint64 position = time % (RequestingDurationMs + RespondingDurationMs + ToolUseDurationMs);

    if (position < RequestingDurationMs) {
        return Mode::Requesting;
    }

    if (position < RequestingDurationMs + RespondingDurationMs) {
        return Mode::Responding;
    }

    return Mode::ToolUse;
}

QString ProgressWordAnimator::star(qint64 time) const
{
    const int frameMs = mode(time) == Mode::Requesting ? RequestingStepMs : FrameMs;
    const qint64 frameTime = time / frameMs * frameMs;
    const double wave = (1 - qCos(frameTime * M_PI * 2 / StarPeriodMs)) / 2;

    return StarFrames.at(qRound(wave * (StarFrames.size() - 1)));
}

int ProgressWordAnimator::starWidth() const
{
    const QFontMetrics metrics(_label->font());
    int width = 0;

    for (const QString& frame : StarFrames) {
        width = qMax(width, metrics.horizontalAdvance(frame));
    }

    // Some slack, as glyphs from fallback fonts can overhang their advance
    return width + 4;
}

void ProgressWordAnimator::setLine(qint64 time, const QString& word)
{
    // The star gets a fixed width cell so the word holds still as the frames change
    _label->setText(QStringLiteral("<table cellspacing=\"0\" cellpadding=\"0\"><tr>"
                                   "<td width=\"%1\" align=\"center\">%2</td>"
                                   "<td style=\"white-space:pre\"> %3</td>"
                                   "</tr></table>")
                    .arg(QString::number(starWidth()), span(star(time), TextColor), word));
}

void ProgressWordAnimator::pickWord()
{
    const QChar ellipsis(0x2026);
    QString message;

    do {
        message = Words.at(QRandomGenerator::global()->bounded(Words.size())) + ellipsis;
    } while (message == _message);

    _message = message;
    _wordElapsed.start();
}
