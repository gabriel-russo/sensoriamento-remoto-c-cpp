#include "rasterqp.h"

#include <QApplication>
#include <QImageReader>

int main ( int argc, char *argv[] )
{
  QApplication app ( argc, argv );

  RasterQP w;
  w.show();

  QImage image ( "lena_gray_256.tif" );

  qDebug() << "Formatos suportados:" << QImageReader::supportedImageFormats();

  if ( !image.isNull() )
  {
    QGraphicsScene *scene = new QGraphicsScene ( &w );

    QGraphicsView *gv = w.getGraphicsView();

    gv->setScene ( scene );

    image = image.convertToFormat ( QImage::Format_Grayscale8 );

    int altura = image.height();
    int largura = image.width();

    for ( int y = 0; y < altura; ++y )
    {
      uchar *linhaPixels = image.scanLine ( y );

      for ( int x = 0; x < largura; ++x )
      {
        linhaPixels[x] = 255 - linhaPixels[x];
      }
    }

    scene->addPixmap ( QPixmap::fromImage ( image, Qt::AutoColor ) );
    scene->setBackgroundBrush ( Qt::gray );
    gv->fitInView ( scene->itemsBoundingRect(), Qt::KeepAspectRatio );
    gv->setRenderHint ( QPainter::Antialiasing );
    gv->setRenderHint ( QPainter::SmoothPixmapTransform );

  }
  else
  {
    qDebug() << "Não foi possível carregar a imagem no painel.";
  }

  return app.exec();
}
