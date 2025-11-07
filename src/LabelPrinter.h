#pragma once

#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QDebug>
#include <QPainter>
#include <QPrinter>
#include <QPrintDialog>
#include <QRectF>

#include <ZXing/MultiFormatWriter.h>
#include <ZXing/BarcodeFormat.h>
#include <ZXing/BitMatrix.h>

class LabelPrinter : public QObject
{
    Q_OBJECT

public:
    // --- Data Structures to map JSON elements ---

    // Rect structure for convenience (x, y, width, height)
    struct RectData {
        qreal x = 0;
        qreal y = 0;
        qreal width = 0;
        qreal height = 0;
        QRectF toQRectF() const { return QRectF(x, y, width, height); }
    };

    // Font style structure
    struct FontData {
        QString family = "Arial";
        int size = 10;
        bool bold = false;
        QFont toQFont() const {
            QFont font(family, size);
            font.setBold(bold);
            return font;
        }
    };
    
    // Column structure for item lists (Section 2 product details)
    struct ColumnData {
        QString id;
        QString name;
        int qty;
        double total;
        qreal widthRatio = 0;
        int alignment = Qt::AlignLeft; // Store QFlags as an integer
    };

    // Element structure for text, barcode, or list items
    struct ElementData {
        QString id;
        QString type;        // e.g., "Text", "Barcode", "ItemList"
        QString text;        // Static text (for labels)
        QString textKey;     // Dynamic data key (e.g., "orderId")
        QString format;      // Format string (e.g., "Total: $%L1")
        int alignment = Qt::AlignLeft;
        FontData font;
        RectData rect;

        // Specific to Barcode elements
        QString barcodeFormat; // "CODE_39"
        QString contentKey;    // Key for data to encode
        RectData imageDimensions; // Preferred image size
        
        // Specific to ItemList elements
        FontData headerFont;
        FontData itemFont;
        qreal rowHeight = 20;
        QList<ColumnData> columns;
    };

    // Section structure (Rect 1, 2, 3)
    struct SectionData {
        QString id;
        QString type; // e.g., "Header", "Body", "Footer"
        RectData rect;
        QList<ElementData> elements;
    };

    // --- Main Layout Structure ---
    struct LayoutData {
        QString name;
        qreal labelWidth = 0;
        qreal labelHeight = 0;
        qreal margin = 0;
        QList<SectionData> sections;
    };

    // --- Member Variable to hold the entire layout ---
    LayoutData m_layout;

public:
    /**
     * @brief Constructor that attempts to load the layout from the JSON file.
     * @param jsonFilePath The path to the labelLayout.json file.
     * @param parent QObject parent.
     */
    explicit LabelPrinter(const QString& jsonFilePath, QObject *parent = nullptr);

    bool isLayoutLoaded() const { return m_layout.labelWidth > 0; }
    
    // Function to initiate printing (will be implemented later)
    void printLabel(const QMap<QString, QVariant>& orderData, QWidget* parentWidget = nullptr);
    void drawItemList(QPainter* painter, const ElementData& element, const QList<LabelPrinter::ColumnData>& items);


private:
    bool loadLayout(const QString& filePath);
    void readRectData(const QJsonObject& json, RectData& data);
    void readFontData(const QJsonObject& json, FontData& data);
    int parseAlignment(const QString& alignmentString) const;
    QList<LabelPrinter::ColumnData> buildOrderItemsFromVariant(const QVariant& variant);
    QImage generateCode39BarcodeImage(const QString& content, int width, int height);

    QPrinter* m_printer;
    QPrintDialog* m_printDialog;
    QPainter* m_painter;
};