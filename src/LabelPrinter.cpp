#include "labelPrinter.h"
#include <QJsonParseError>

// Constructor: Initiates the loading process
LabelPrinter::LabelPrinter(const QString& jsonFilePath, QObject *parent)
    : QObject(parent)
{
    if (!loadLayout(jsonFilePath)) {
        qWarning() << "Failed to load print layout from:" << jsonFilePath;
    } 
    else {
        qDebug() << "Successfully loaded layout:" << m_layout.name;
        m_printer = new QPrinter(QPrinter::HighResolution);
        m_printer->setResolution(300); // Set high resolution for label printing
        m_printer->setFullPage(true);
        m_printDialog = new QPrintDialog(m_printer, nullptr);
        m_painter = new QPainter();
    }
}

// Helper: Read a RectData structure from a JSON object
void LabelPrinter::readRectData(const QJsonObject& json, RectData& data)
{
    data.x = json.value("x").toDouble(0);
    data.y = json.value("y").toDouble(0);
    data.width = json.value("width").toDouble(0);
    data.height = json.value("height").toDouble(0);
}

// Helper: Read a FontData structure from a JSON object
void LabelPrinter::readFontData(const QJsonObject& json, FontData& data)
{
    data.family = json.value("Family").toString("Arial");
    data.size = json.value("Size").toInt(10);
    data.bold = json.value("Bold").toBool(false);
}

// Helper: Convert JSON alignment string to Qt flags (Qt::AlignRight | Qt::AlignVCenter)
int LabelPrinter::parseAlignment(const QString& alignmentString) const
{
    int flags = 0;
    QStringList parts = alignmentString.split('|', Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        QString trimmedPart = part.trimmed();
        if (trimmedPart == "AlignLeft") flags |= Qt::AlignLeft;
        else if (trimmedPart == "AlignRight") flags |= Qt::AlignRight;
        else if (trimmedPart == "AlignHCenter") flags |= Qt::AlignHCenter;
        else if (trimmedPart == "AlignTop") flags |= Qt::AlignTop;
        else if (trimmedPart == "AlignBottom") flags |= Qt::AlignBottom;
        else if (trimmedPart == "AlignVCenter") flags |= Qt::AlignVCenter;
    }
    return flags;
}

// Main function to load and parse the JSON file
bool LabelPrinter::loadLayout(const QString &filePath)
{   

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Cannot open JSON file for reading:" << filePath;
        return false;
    }

    QByteArray jsonData = file.readAll();
    file.close();
    qDebug()<<"jsonData:"<<jsonData;
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qCritical() << "JSON parse error:" << parseError.errorString();
        return false;
    }

    if (!doc.isObject()) {
        qCritical() << "JSON root is not an object.";
        return false;
    }

    QJsonObject root = doc.object();
    m_layout.name = root.value("LayoutName").toString();

    // --- Read Label Dimensions ---
    QJsonObject dimObj = root.value("LabelDimensions").toObject();
    m_layout.labelWidth = dimObj.value("Width").toDouble(0);
    m_layout.labelHeight = dimObj.value("Height").toDouble(0);
    m_layout.margin = dimObj.value("Margin").toDouble(0);

    // --- Read Sections ---
    QJsonArray sectionsArray = root.value("Sections").toArray();
    for (const QJsonValue& sectionValue : sectionsArray) {
        QJsonObject sectionObj = sectionValue.toObject();
        SectionData sectionData;
        sectionData.id = sectionObj.value("Id").toString();
        sectionData.type = sectionObj.value("Type").toString();
        readRectData(sectionObj.value("Rect").toObject(), sectionData.rect);

        // --- Read Elements within the Section ---
        QJsonArray elementsArray = sectionObj.value("Elements").toArray();
        for (const QJsonValue& elementValue : elementsArray) {
            QJsonObject elementObj = elementValue.toObject();
            ElementData elementData;
            elementData.id = elementObj.value("Id").toString();
            elementData.type = elementObj.value("Type").toString();
            elementData.text = elementObj.value("Text").toString();
            elementData.textKey = elementObj.value("TextKey").toString();
            elementData.format = elementObj.value("Format").toString();
            elementData.alignment = parseAlignment(elementObj.value("Alignment").toString());

            readRectData(elementObj.value("Rect").toObject(), elementData.rect);

            if (elementObj.contains("Font")) {
                readFontData(elementObj.value("Font").toObject(), elementData.font);
            }

            // Read Barcode-specific data
            if (elementData.type == "Barcode") {
                elementData.barcodeFormat = elementObj.value("BarcodeFormat").toString();
                elementData.contentKey = elementObj.value("ContentKey").toString();
                readRectData(elementObj.value("ImageDimensions").toObject(), elementData.imageDimensions);
            }

            // Read ItemList-specific data
            if (elementData.type == "ItemList") {
                readFontData(elementObj.value("HeaderFont").toObject(), elementData.headerFont);
                readFontData(elementObj.value("ItemFont").toObject(), elementData.itemFont);
                elementData.rowHeight = elementObj.value("RowHeight").toDouble(20);

                QJsonArray columnsArray = elementObj.value("Columns").toArray();
                for (const QJsonValue& columnValue : columnsArray) {
                    QJsonObject columnObj = columnValue.toObject();
                    ColumnData columnData;
                    columnData.name = columnObj.value("Name").toString();
                    columnData.widthRatio = columnObj.value("WidthRatio").toDouble(0);
                    columnData.alignment = parseAlignment(columnObj.value("Alignment").toString());
                    elementData.columns.append(columnData);
                }
            }
            sectionData.elements.append(elementData);
        }
        m_layout.sections.append(sectionData);
    }

    return true;
}

// NOTE: The printLabel implementation (using QPainter and the m_layout data)
// is omitted here for brevity but would follow the logic defined in your earlier response.
// The main difference is that all coordinates, fonts, and types are now read from m_layout.
void LabelPrinter::printLabel(const QMap<QString, QVariant>& orderData, QWidget* parentWidget) {
    if (!isLayoutLoaded()) {
        qWarning() << "Cannot print: Layout not loaded.";
        return;
    }
    
    // QPrinter and QPainter setup would go here, iterating over m_layout.sections
    // and using the orderData map to substitute 'TextKey' values.
    qDebug() << "Initiating print job for order data...";
    // ... actual QPrinter/QPainter logic using m_layout members ...
    // qreal scaleX = m_printer->width() / m_layout.labelWidth;
    // qreal scaleY = m_printer->height() / m_layout.labelHeight;

    // Use the smaller scale factor to ensure everything fits on the page
    // qreal scaleFactor = qMin(scaleX, scaleY);

    // Apply the scaling transformation
    // m_painter->scale(scaleFactor, scaleFactor);
    if (m_printDialog->exec() == QDialog::Rejected) return;


    if (!m_painter->begin(m_printer)) {
        qCritical() << "Failed to begin QPainter on printer.";
        return;
    }

    m_painter->setRenderHint(QPainter::Antialiasing);
  // ... actual QPrinter/QPainter logic using m_layout members ...
    qreal scaleX = m_printer->width() / m_layout.labelWidth;
    qreal scaleY = m_printer->height() / m_layout.labelHeight;

    // Use the smaller scale factor to ensure everything fits on the page
    qreal scaleFactor = qMin(scaleX, scaleY);

    // Apply the scaling transformation
    m_painter->scale(scaleFactor, scaleFactor);
    
    //Create Order List from orderData
    QList<LabelPrinter::ColumnData> orderItems;
    if (orderData.contains("productName")) {
        // Retrieve the complex QList<OrderItem> type using the declared metatype
        //orderItems = buildOrderItemsFromVariant(orderData.value("productName"));
    }

    // Iterate over sections and elements to draw them
    for (const SectionData& section : m_layout.sections) {
        QRectF sectionRect = section.rect.toQRectF();
        // Optionally draw section boundaries for debugging
        m_painter->setPen(QPen(Qt::DashLine));
        m_painter->drawRect(sectionRect);
        for (const ElementData& element : section.elements) {
            QRectF drawRect = element.rect.toQRectF();

            if (element.type == "Text") {
                QString displayText = element.text;
                if (!element.textKey.isEmpty() && orderData.contains(element.textKey)) {
                    QVariant value = orderData.value(element.textKey);
                    if (!element.format.isEmpty()) {
                        displayText = element.format;
                        displayText.replace("%L1", value.toString());
                    } else {
                        displayText = value.toString();
                    }
                }

                QFont font = element.font.toQFont();
                m_painter->setFont(font);
                m_painter->drawText(drawRect, element.alignment, displayText);
            }
            else if (element.type == "ItemList") {
                // Call helper function to draw headers, separator, and all items
                // Note: drawItemList must handle positioning within its rect.
                // We'll ignore the return value here, as the total is fixed by Rect.
                drawItemList(m_painter, element, orderItems);
                
            }
            else if (element.type == "Barcode") {
                if (orderData.contains(element.contentKey)) {
                    QString barcodeContent = orderData.value(element.contentKey).toString();
                    int w = 600;//element.imageDimensions.width;
                    int h = 80;//element.imageDimensions.height;
                    
                    QImage barcodeImage = generateCode39BarcodeImage(barcodeContent, w, h);

                    if (!barcodeImage.isNull()) {
                        // Calculate position to center the image within its elementRect
                        qreal x = drawRect.x() + (drawRect.width() - w) / 2.0;
                        qreal y = drawRect.y() + (drawRect.height() - h) / 2.0;
                        m_painter->drawImage(x, y, barcodeImage);
                    } else {
                        m_painter->drawText(drawRect, Qt::AlignCenter, "Barcode Error");
                    }
                }
            }
        }
    }
    m_painter->end();
    qDebug() << "Print job completed successfully.";
}

// Item List Drawing Helper (Handles Section 2's dynamic product list)
void LabelPrinter::drawItemList(QPainter* painter, const ElementData& element, const QList<LabelPrinter::ColumnData>& items)
{
    QRectF listRect = element.rect.toQRectF();
    qreal currentY = listRect.top();
    qreal columnX = listRect.left();
    qreal availableWidth = listRect.width();

    // 1. Draw Headers
    painter->setFont(element.headerFont.toQFont());
    for (const ColumnData& col : element.columns) {
        qreal colWidth = availableWidth * col.widthRatio;
        QRectF headerRect(columnX, currentY, colWidth, element.rowHeight);
        painter->drawText(headerRect, col.alignment | Qt::TextWordWrap, col.name);
        columnX += colWidth;
    }
    currentY += element.rowHeight;
    painter->drawLine(listRect.left(), currentY - 2, listRect.right(), currentY - 2); // Separator line

    // 2. Draw Items
    painter->setFont(element.itemFont.toQFont());
    for (const LabelPrinter::ColumnData& item : items) {
        columnX = listRect.left(); // Reset X for each row
        
        for (const ColumnData& col : element.columns) {
            qreal colWidth = availableWidth * col.widthRatio;
            QRectF itemRect(columnX, currentY, colWidth, element.rowHeight);
            
            QString text;
            if (col.name == "Product") text = item.name;
            else if (col.name == "Qty") text = QString::number(item.qty);
            else if (col.name == "Price") text = QString("$%L1").arg(item.total, 0, 'f', 2);
            
            painter->drawText(itemRect, col.alignment | Qt::AlignVCenter, text);
            columnX += colWidth;
        }
        currentY += element.rowHeight;
    }
}

QList<LabelPrinter::ColumnData> LabelPrinter::buildOrderItemsFromVariant(const QVariant& variant) {
    QList<LabelPrinter::ColumnData> itemList;
    QVariantList variantList = variant.toList();
    for (const QVariant& itemVar : variantList) {
        QVariantMap itemMap = itemVar.toMap();
        LabelPrinter::ColumnData itemData;
        itemData.name = itemMap.value("name").toString();
        itemData.qty = itemMap.value("qty").toInt();
        itemData.total = itemMap.value("price").toDouble();
        itemList.append(itemData);
    }
    return itemList;
}

QImage LabelPrinter::generateCode39BarcodeImage(const QString& content, int width, int height)
{
    // Implementation uses zxing-cpp as previously discussed
    std::string contentStr = content.toUtf8().toStdString();
    try {
        ZXing::MultiFormatWriter writer(ZXing::BarcodeFormat::Code39);
        writer.setMargin(10); 
        ZXing::BitMatrix bitMatrix = writer.encode(contentStr, width, height);

        QImage image(bitMatrix.width(), bitMatrix.height(), QImage::Format_Grayscale8);
        for (int y = 0; y < bitMatrix.height(); ++y) {
            uchar* line = image.scanLine(y);
            for (int x = 0; x < bitMatrix.width(); ++x) {
                line[x] = bitMatrix.get(x, y) ? 0 : 255;
            }
        }
        return image;
    } catch (const std::exception& e) {
        qCritical() << "ZXing-CPP Error:" << e.what();
        return QImage();
    }
}