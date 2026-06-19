#include "treeviewer.h"
#include "styles.h"
#include "toast.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QMouseEvent>
#include <QJsonArray>
#include <QPainterPath>
#include <QSvgGenerator>
#include <QFileDialog>
#include <QtMath>


const QVector<QColor> TreeCanvas::LEVEL_COLORS = {
    QColor("#4f6ef7"), QColor("#3dba6a"), QColor("#e0a052"),
    QColor("#e05252"), QColor("#a052e0"), QColor("#52c0e0")
};


TreeCanvas::TreeCanvas(QWidget* p) : QWidget(p) {
    setMinimumSize(800, 500);
    setMouseTracking(true);
    setCursor(Qt::OpenHandCursor);
}

void TreeCanvas::setRoot(TreeNode* root) {
    m_root = root;
    if (!root) return;
    layoutNode(root, 0, 0, NODE_W + H_GAP);

    double totalH = subtreeHeight(root) * (NODE_H + V_GAP);
    double totalW = 0;
    std::function<void(TreeNode*)> calcW = [&](TreeNode* n) {
        totalW = qMax(totalW, n->rect.right());
        for (auto* c : n->children) calcW(c);
    };
    calcW(root);
    setMinimumSize(qMax(800, int(totalW)+80), qMax(500, int(totalH)+80));
    m_offset = QPointF(40, height()/2.0 - totalH/2.0);
    update();
}

double TreeCanvas::subtreeHeight(TreeNode* n) const {
    if (n->children.isEmpty()) return 1;
    double h = 0;
    for (auto* c : n->children) h += subtreeHeight(c);
    return h;
}

void TreeCanvas::layoutNode(TreeNode* node, double x, double y, double hSpacing) {
    double totalH = subtreeHeight(node) * (NODE_H + V_GAP);
    node->rect = QRectF(x, y - NODE_H/2.0, NODE_W, NODE_H);

    if (node->children.isEmpty()) return;
    double cy = y - totalH/2.0 + (NODE_H + V_GAP)/2.0;
    for (auto* child : node->children) {
        double ch = subtreeHeight(child) * (NODE_H + V_GAP);
        layoutNode(child, x + hSpacing, cy + ch/2.0, hSpacing);
        cy += ch;
    }
}

QSize TreeCanvas::sizeHint() const { return minimumSize(); }

void TreeCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(m_offset);
    p.scale(m_scale, m_scale);

    if (!m_root) return;


    std::function<void(TreeNode*)> drawEdges = [&](TreeNode* n) {
        for (auto* c : n->children) {
            drawEdge(p, n, c);
            drawEdges(c);
        }
    };
    drawEdges(m_root);


    std::function<void(TreeNode*)> drawNodes = [&](TreeNode* n) {
        drawNode(p, n);
        for (auto* c : n->children) drawNodes(c);
    };
    drawNodes(m_root);
}

void TreeCanvas::drawEdge(QPainter& p, TreeNode* parent, TreeNode* child) {
    QColor col = LEVEL_COLORS[qMin(child->level, LEVEL_COLORS.size()-1)];
    col.setAlpha(120);
    p.setPen(QPen(col, 2.0, Qt::SolidLine, Qt::RoundCap));

    QPointF start(parent->rect.right(), parent->rect.center().y());
    QPointF end(child->rect.left(), child->rect.center().y());
    double cx = (start.x() + end.x()) / 2.0;

    QPainterPath path;
    path.moveTo(start);
    path.cubicTo(QPointF(cx, start.y()), QPointF(cx, end.y()), end);
    p.drawPath(path);
}

void TreeCanvas::drawNode(QPainter& p, TreeNode* n) {
    QColor col = LEVEL_COLORS[qMin(n->level, LEVEL_COLORS.size()-1)];
    QRectF r = n->rect;


    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0,0,0,60));
    p.drawRoundedRect(r.adjusted(3,3,3,3), 10, 10);


    QLinearGradient grad(r.topLeft(), r.bottomRight());
    grad.setColorAt(0, col.darker(150));
    grad.setColorAt(1, col.darker(200));
    p.setBrush(grad);
    p.setPen(QPen(col, 1.5));
    p.drawRoundedRect(r, 10, 10);


    p.setPen(Qt::white);
    QFont font("Segoe UI", n->level==0 ? 11 : 9);
    font.setBold(n->level <= 1);
    p.setFont(font);

    QFontMetrics fm(font);
    QString label = fm.elidedText(n->label, Qt::ElideRight, int(r.width())-16);
    p.drawText(r.adjusted(8,0,-8,0), Qt::AlignCenter|Qt::TextWordWrap, label);
}

void TreeCanvas::wheelEvent(QWheelEvent* e) {
    double factor = (e->angleDelta().y() > 0) ? 1.12 : 0.9;
    m_scale = qBound(0.3, m_scale * factor, 3.0);
    update();
}

void TreeCanvas::mousePressEvent(QMouseEvent* e) {
    if (e->button()==Qt::LeftButton) {
        m_dragging=true; m_dragStart=e->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

void TreeCanvas::mouseMoveEvent(QMouseEvent* e) {
    if (m_dragging) {
        m_offset += (e->pos() - m_dragStart);
        m_dragStart = e->pos();
        update();
    }
}

void TreeCanvas::mouseReleaseEvent(QMouseEvent*) {
    m_dragging=false; setCursor(Qt::OpenHandCursor);
}

TreeViewer::TreeViewer(const QJsonObject& data, bool darkTheme, QWidget* parent) : QWidget(parent) {
    setWindowTitle("🌳 Arbre des concepts — " + data["titre"].toString());
    setMinimumSize(900, 600); resize(1000, 680);
    setStyleSheet(darkTheme ? AppStyles::dark() : AppStyles::light());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(16,14,16,14); root->setSpacing(10);

    QLabel* hdr = new QLabel("🌳  " + data["titre"].toString());
    hdr->setStyleSheet(QString("font-size:18px;font-weight:700;color:%1;")
                        .arg(darkTheme ? "#fff" : "#1a1a2e"));
    root->addWidget(hdr);

    QLabel* hint = new QLabel("🖱️ Glissez pour déplacer · 🖱️ Molette pour zoomer");
    hint->setObjectName("info"); root->addWidget(hint);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(darkTheme
        ? "QScrollArea{background:#0f1117;border:1px solid #2a2e3d;border-radius:10px;}"
        : "QScrollArea{background:#f5f6fa;border:1px solid #ddd;border-radius:10px;}");

    m_canvas = new TreeCanvas(scroll);
    m_root = parseNode(data["racine"].toObject(), 0);
    m_canvas->setRoot(m_root);
    scroll->setWidget(m_canvas);
    root->addWidget(scroll, 1);

    QHBoxLayout* btnRow = new QHBoxLayout;
    QPushButton* btnZoomIn  = new QPushButton("🔍+"); btnZoomIn->setObjectName("secondary"); btnZoomIn->setFixedSize(42,36);
    QPushButton* btnZoomOut = new QPushButton("🔍-"); btnZoomOut->setObjectName("secondary"); btnZoomOut->setFixedSize(42,36);
    QPushButton* btnExport  = new QPushButton("💾 Exporter SVG"); btnExport->setObjectName("primary");
    QPushButton* btnClose   = new QPushButton("Fermer"); btnClose->setObjectName("secondary");

    connect(btnZoomIn,  &QPushButton::clicked, m_canvas, [this]{ m_canvas->zoomIn(); });
    connect(btnZoomOut, &QPushButton::clicked, m_canvas, [this]{ m_canvas->zoomOut(); });
    connect(btnExport,  &QPushButton::clicked, this,   &TreeViewer::exportSvg);
    connect(btnClose,   &QPushButton::clicked, this,   &QWidget::hide);

    btnRow->addWidget(btnZoomIn); btnRow->addWidget(btnZoomOut);
    btnRow->addStretch(); btnRow->addWidget(btnExport); btnRow->addWidget(btnClose);
    root->addLayout(btnRow);
}

TreeViewer::~TreeViewer() { delete m_root; }

TreeNode* TreeViewer::parseNode(const QJsonObject& obj, int level) {
    auto* node = new TreeNode;
    node->label  = obj["label"].toString();
    node->detail = obj["detail"].toString();
    node->level  = level;
    for (const auto& cv : obj["enfants"].toArray())
        node->children.append(parseNode(cv.toObject(), level+1));
    return node;
}

void TreeViewer::exportSvg() {
    QString path = QFileDialog::getSaveFileName(this,"Exporter SVG","arbre_concepts.svg","SVG (*.svg)");
    if (path.isEmpty()) return;

    Toast::show(this,"Export SVG : fonctionnalité bientôt disponible !",Toast::Info);
}
