#include "rasterqp.h"

#include <QApplication>
#include <QImageReader>

int main ( int argc, char *argv[] )
{
  QApplication app ( argc, argv );

  RasterQP w;
  w.show();

  return app.exec();
}
