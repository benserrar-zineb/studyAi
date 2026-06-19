#pragma once
#include <QDialog>
#include <QWidget>
#include <QJsonObject>
#include <QScrollArea>
#include <QPainter>
#include <QWheelEvent>
struct TreeNode {
    QString label;
    QString detail;
    QVector<TreeNode*> children;
    QRectF  rect;
    int     level = 0;
    ~TreeNode() { qDeleteAll(children); }
};
class TreeCanvas : public QWidget {
    Q_OBJECT
public:
    explicit TreeCanvas(QWidget* parent = nullptr);
    void setRoot(TreeNode* root);
    QSize sizeHint() const override;
    void zoomIn()  { m_scale = qMin(m_scale * 1.15, 3.0); update(); }
    void zoomOut() { m_scale = qMax(m_scale * 0.87, 0.3); update(); }

protected:
    void paintEvent(QPaintEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;

private:
    void  layoutNode(TreeNode* node, double x, double y, double hSpacing);
    void  drawNode(QPainter& p, TreeNode* node);
    void  drawEdge(QPainter& p, TreeNode* parent, TreeNode* child);
    double subtreeHeight(TreeNode* node) const;

    TreeNode* m_root   = nullptr;
    double    m_scale  = 1.0;
    QPointF   m_offset;
    QPoint    m_dragStart;
    bool      m_dragging = false;

    static const QVector<QColor> LEVEL_COLORS;
    static const int NODE_W = 150;
    static const int NODE_H = 44;
    static const int H_GAP  = 60;
    static const int V_GAP  = 18;
};
class TreeViewer : public QWidget {
    Q_OBJECT
public:
    explicit TreeViewer(const QJsonObject& data, bool darkTheme = true, QWidget* parent = nullptr);
    ~TreeViewer();
    TreeCanvas* canvas() const { return m_canvas; }
private:
    TreeNode*   parseNode(const QJsonObject& obj, int level);
    void        exportSvg();
    TreeNode*   m_root   = nullptr;
    TreeCanvas* m_canvas = nullptr;
};