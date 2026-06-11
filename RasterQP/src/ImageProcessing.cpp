#include "ImageProcessing.h"
#include <QImage>


void ImageProcessing::negative ( QImage &image )
{
  int height = image.height();
  int width = image.width();

  for ( int y = 0; y < height; ++y )
  {
    uchar *line = image.scanLine ( y );

    for ( int x = 0; x < width; ++x )
    {
      line[x] = 255 - line[x];
    }
  }
}
