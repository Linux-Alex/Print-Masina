#ifndef PRINTERSVGWIDGET_H
#define PRINTERSVGWIDGET_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsSvgItem>
#include <QResizeEvent>

class PrinterSvgWidget : public QGraphicsView
{
    Q_OBJECT
    Q_PROPERTY(QColor backgroundColor READ backgroundColor WRITE setBackgroundColor NOTIFY backgroundColorChanged)
    Q_PROPERTY(qreal svgScale READ svgScale WRITE setSvgScale NOTIFY svgScaleChanged)
    Q_PROPERTY(bool keepAspectRatio READ keepAspectRatio WRITE setKeepAspectRatio NOTIFY keepAspectRatioChanged)
    Q_PROPERTY(int padding READ padding WRITE setPadding)  // Add this line

public:
    explicit PrinterSvgWidget(QWidget *parent = nullptr);
    ~PrinterSvgWidget();

    // Background color property
    QColor backgroundColor() const;
    void setBackgroundColor(const QColor &color);

    // SVG scale property (1.0 = original size)
    qreal svgScale() const;
    void setSvgScale(qreal scale);

    // Aspect ratio property
    bool keepAspectRatio() const;
    void setKeepAspectRatio(bool keep);

    // Padding property
    int padding() const;
    void setPadding(int padding);

    // Get the SVG item (for advanced manipulation)
    QGraphicsSvgItem* svgItem() const;

    // Refresh/update display
    void refresh();

public slots:
    void fitToView();
    void resetScale();

signals:  // Add this signals section
    void backgroundColorChanged(const QColor &color);
    void svgScaleChanged(qreal scale);
    void keepAspectRatioChanged(bool keep);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void setupSvg();
    void updateSvgPosition();
    QByteArray createSvgData() const;

private:
    QGraphicsScene *m_scene;
    QGraphicsSvgItem *m_svgItem;
    QColor m_backgroundColor;
    qreal m_svgScale;
    bool m_keepAspectRatio;
    int m_padding;
};

#endif // PRINTERSVGWIDGET_H
