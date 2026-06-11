#include "rasterqp.h"
#include "ui_rasterqp.h"
#include "ImageProcessing.h"
#include <QFileDialog>

RasterQP::RasterQP ( QWidget *parent )
  : QMainWindow ( parent )
  , m_ui ( new Ui::RasterQP )
  , raster ( nullptr )
{
  m_ui->setupUi ( this );

  if ( this->scene == nullptr )
  {
    this->scene = new QGraphicsScene ( this );
    this->m_ui->graphicsView->setScene ( this->scene );
  }
}

RasterQP::~RasterQP() = default;

QGraphicsScene * RasterQP::getScene() const
{
  return this->scene;
}

void RasterQP::plot ( bool clear = false ) const
{
  auto *scene = this->getScene();

  if ( clear )
  {
    scene->clear();
    scene->update();
  }

  scene->addPixmap ( QPixmap::fromImage ( this->raster->convertToFormat ( QImage::Format_Grayscale8 ),Qt::AutoColor ) );
  scene->setBackgroundBrush ( Qt::gray );
  scene->setSceneRect ( this->raster->rect() );
  this->m_ui->graphicsView->fitInView ( scene->itemsBoundingRect(), Qt::KeepAspectRatio );
  this->m_ui->graphicsView->setRenderHint ( QPainter::Antialiasing );
  this->m_ui->graphicsView->setRenderHint ( QPainter::SmoothPixmapTransform );
}

void RasterQP::on_actionCarregar_triggered()
{
  QFileDialog fileDialog ( this );
  fileDialog.setFileMode ( QFileDialog::ExistingFile );
  fileDialog.setNameFilter ( tr ( "Raster File (*.tif *.tiff)" ) );

  if ( fileDialog.exec() )
  {
    if ( !fileDialog.selectedFiles().empty() )
    {
      std::string path = fileDialog.selectedFiles().at ( 0 ).toStdString();

      if ( this->raster == nullptr )
      {
        this->raster = new QImage ( QImage ( path.c_str() ).convertToFormat ( QImage::Format_Grayscale8 ) );
        this->plot();
        return;
      }

      delete this->raster;
      this->raster = new QImage ( QImage ( path.c_str() ).convertToFormat ( QImage::Format_Grayscale8 ) );
      this->plot ( true );
    }
  }
}

void RasterQP::on_actionNegativo_triggered()
{
  if ( this->raster != nullptr )
  {
    ImageProcessing::negative ( *this->raster );
    this->plot ( true );
  }
}

#include "moc_rasterqp.cpp"
