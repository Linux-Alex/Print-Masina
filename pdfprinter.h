#ifndef PDFPRINTER_H
#define PDFPRINTER_H

#include <QString>
#include <functional>

class QPainter;
class QPdfDocument;
class QPrinter;

namespace PdfPrinter
{
bool drawDocument(QPdfDocument &document, QPrinter &printer, QPainter &painter,
                  bool &hasPages, const std::function<bool()> &canContinue);
}

#endif
