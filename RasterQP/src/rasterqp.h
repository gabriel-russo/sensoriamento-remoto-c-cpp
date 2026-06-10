#ifndef RASTERQP_H
#define RASTERQP_H

#include <QMainWindow>
#include <QPointer>
#include <QGraphicsView>
#include <memory>

namespace Ui
{
class RasterQP;
}

class RasterQP : public QMainWindow
{
  Q_OBJECT

public:
  explicit RasterQP ( QWidget *parent = nullptr );
  ~RasterQP() override;

public:
  QGraphicsScene* getScene() const;
  void plot ( bool clear ) const;

private:
  const std::unique_ptr<Ui::RasterQP> m_ui;
  QImage *raster = nullptr;
  QGraphicsScene *scene = nullptr;

private slots:
  void on_actionCarregar_triggered();
  void on_actionNegativo_triggered();
};

#endif // RASTERQP_H
