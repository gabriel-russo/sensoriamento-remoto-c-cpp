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
  QGraphicsView* getGraphicsView() const;

private:
  const std::unique_ptr<Ui::RasterQP> m_ui;
};

#endif // RASTERQP_H
