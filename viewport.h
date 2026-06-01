#ifndef VIEWPORT_H
#define VIEWPORT_H

#include <QWidget>
#include "app_context.h"

class Viewport : public QWidget {
    Q_OBJECT
public:
    explicit Viewport(QWidget *parent = nullptr);
    void setContext(AppContext *ctx);
    void refresh();
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    AppContext *ctx_;
};

#endif
