#include "rasterqp.h"
#include "ui_rasterqp.h"

RasterQP::RasterQP ( QWidget *parent )
  : QMainWindow ( parent )
  , m_ui ( new Ui::RasterQP )
{
  m_ui->setupUi ( this );
}

RasterQP::~RasterQP() = default;

QGraphicsView * RasterQP::getGraphicsView() const
{
  return this->m_ui->graphicsView;
}

#include "moc_rasterqp.cpp"
