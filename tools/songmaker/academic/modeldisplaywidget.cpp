#include "modeldisplaywidget.h"

ModelDisplayWidget::ModelDisplayWidget(QWidget* parent)
    : QWidget{parent}
{
    _layerSizes = {2, 3, 4};
}

void ModelDisplayWidget::setLayerSizes(const std::vector<int>& layerSizes)
{
    _layerSizes = layerSizes;
    update();
}

void ModelDisplayWidget::paintEvent(QPaintEvent* event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setPen(QPen(Qt::blue, 2));
    painter.setBrush(QBrush(Qt::white));

    painter.fillRect(rect(), Qt::white);

    QList<QPoint> previousPoints;
    QList<QPoint> newPoints;

    int intnlLayers = _layerSizes.size();
    int totalLayers = intnlLayers + 4;

    int nodePaddingY = height() / 10;
    int maxNodesInLayer = *std::max_element(_layerSizes.begin(), _layerSizes.end());
    int nodeDiameter = qMin(32, qMax(2, (height() - ((maxNodesInLayer - 1) * nodePaddingY)) / maxNodesInLayer));
    int nodePaddingX = width() / 20;

    QString text = "x1";
    int textWidth = painter.fontMetrics().horizontalAdvance(text);
    int textHeight = painter.fontMetrics().height();

    int x = ((width() - figureSize().width()) / 2) + 24;
    int y = (height() / 2);

    y -= 32;

    previousPoints.push_back(QPoint(x + ((nodeDiameter + nodePaddingX) / 4), y));

    painter.save();
    painter.translate(x, y);
    QRect textRect = QRect((-textWidth / 2), (-textHeight / 2), textWidth, textHeight);
    painter.drawText(textRect, text);
    painter.restore();

    y += 32;

    previousPoints.push_back(QPoint(x + ((nodeDiameter + nodePaddingX) / 4), y));

    text = "•••";
    textWidth = painter.fontMetrics().horizontalAdvance(text);
    textHeight = painter.fontMetrics().height();

    painter.save();
    painter.translate(x, y);
    painter.rotate(270);
    textRect = QRect((-textWidth / 2), (-textHeight / 2), textWidth, textHeight);
    painter.drawText(textRect, text);
    painter.restore();

    y += 32;

    previousPoints.push_back(QPoint(x + ((nodeDiameter + nodePaddingX) / 4), y));

    text = "xn";
    textWidth = painter.fontMetrics().horizontalAdvance(text);
    textHeight = painter.fontMetrics().height();

    painter.save();
    painter.translate(x, y);
    textRect = QRect((-textWidth / 2), (-textHeight / 2), textWidth, textHeight);
    painter.drawText(textRect, text);
    painter.restore();

    painter.setPen(QPen(painter.pen().color(), 1));
    for (int i = 0; i < intnlLayers; i++) {
        for (int j = 0; j < _layerSizes[i]; j++) {
            int x = ((width() - figureSize().width()) / 2) + (48 + nodePaddingX) + (((nodeDiameter + nodePaddingX) * i));
            int y = ((height() - (nodeDiameter * _layerSizes[i]) - (nodePaddingY * (_layerSizes[i] - 1))) / 2) + ((nodeDiameter + nodePaddingY) * j);
            newPoints.push_back(QPoint(x + ((1 * nodeDiameter)/2), y + (nodeDiameter / 2)));
            for (int k = 0; k < previousPoints.size(); k++) {
                painter.drawLine(previousPoints[k], QPoint(x + (nodeDiameter / 2), y + (nodeDiameter / 2)));
            }
        }
        previousPoints = newPoints;
        newPoints.clear();
    }

    x = ((width() - figureSize().width()) / 2) + (48 + nodePaddingX) + (((nodeDiameter + nodePaddingX) * intnlLayers));
    y = nodePaddingY;

    int x_prev = x;
    x = x_prev;
    painter.setPen(QPen(painter.pen().color(), 1));
    for (int i = 0; i < 2; i++) {
        x += i * ((width() / 24) + nodePaddingX);

        for (int k = 0; k < previousPoints.size(); k++) {
            painter.drawLine(previousPoints[k], QPoint(x + ((width() / 24) / 2), height() / 2));
        }

        newPoints = {QPoint(x + ((width() / 24) / 2), height() / 2)};
        previousPoints = newPoints;
        newPoints.clear();
    }

    newPoints = {previousPoints[0] + QPoint((width() / 24) + nodePaddingX, 0)};
    painter.drawLine(previousPoints[0], newPoints[0]);
    painter.drawLine(newPoints[0], newPoints[0] + QPoint(-8, -8));
    painter.drawLine(newPoints[0], newPoints[0] + QPoint(-8,  8));

    painter.setPen(QPen(painter.pen().color(), 2));
    for (int i = 0; i < intnlLayers; i++) {
        for (int j = 0; j < _layerSizes[i]; j++) {
            int x = ((width() - figureSize().width()) / 2) + (48 + nodePaddingX) + (((nodeDiameter + nodePaddingX) * i));
            int y = ((height() - (nodeDiameter * _layerSizes[i]) - (nodePaddingY * (_layerSizes[i] - 1))) / 2) + ((nodeDiameter + nodePaddingY) * j);

            QRect nodeRect(QPoint(x, y), QSize(nodeDiameter, nodeDiameter));

            painter.drawEllipse(nodeRect);
        }
    }

    x = x_prev;
    painter.setPen(QPen(painter.pen().color(), 2));
    for (int i = 0; i < 2; i++) {
        x += i * ((width() / 24) + nodePaddingX);
        QRect layerRect(QPoint(x, y), QSize(width() / 24, (height() - (2 * nodePaddingY))));
        painter.drawRect(layerRect);

        int textX = x + ((width() / 24) / 2);
        int textY = height() / 2;

        painter.save();
        painter.translate(textX, textY);
        painter.rotate(270);
        QString text = i == 0 ? "tanh" : "softmax";
        int textWidth = painter.fontMetrics().horizontalAdvance(text);
        int textHeight = painter.fontMetrics().height();
        QRect textRect = QRect((-textWidth / 2), (-textHeight / 2), textWidth, textHeight);
        painter.drawText(textRect, Qt::AlignCenter, text);
        painter.restore();
    }
}

QSize ModelDisplayWidget::figureSize()
{
    int intnlLayers = _layerSizes.size();
    int totalLayers = intnlLayers + 4;

    int nodePaddingY = height() / 10;
    int maxNodesInLayer = *std::max_element(_layerSizes.begin(), _layerSizes.end());
    int nodeDiameter = qMin(32, qMax(2, (height() - ((maxNodesInLayer - 1) * nodePaddingY)) / maxNodesInLayer));
    int nodePaddingX = width() / 20;

    int figureWidth = 48 + (intnlLayers * nodeDiameter) + (3 * (width() / 24)) + ((totalLayers - 1) * nodePaddingX);
    int figureHeight = (maxNodesInLayer * nodeDiameter) + ((maxNodesInLayer - 1) * nodePaddingY);

    return QSize(figureWidth, figureHeight);
}
