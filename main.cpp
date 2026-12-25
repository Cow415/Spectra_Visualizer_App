#include <clocale>
#include <QtWidgets>
#include "spectrum.hpp"

struct Trace {
    QString name;
    Table rows;
    int x, y;
    QColor color;
    bool visible=true;
};

class Plot : public QWidget {
public:
    std::vector<Trace> traces;
    bool normalized=false, zoomed=false;
    double left=0,right=1;
    int anchor=-1, cursorX=-1;
    Plot(){setMinimumSize(480,340);setMouseTracking(true);}
    QRectF chart() const { return QRectF(92,40,width()-130,height()-100); }
    void reset(){zoomed=false;anchor=-1;update();}
    double fromPixel(int x) const {
        auto box=chart();
        return left+(right-left)*std::clamp((x-box.left())/box.width(),0.,1.);
    }
    void mousePressEvent(QMouseEvent* e) override {
        if(chart().contains(e->position())) anchor=e->pos().x();
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if(anchor>=0 && std::abs(e->pos().x()-anchor)>6){
            double a=fromPixel(anchor), b=fromPixel(e->pos().x());
            if(a!=b){left=std::min(a,b);right=std::max(a,b);zoomed=true;}
        }
        anchor=-1;update();
    }
    void mouseDoubleClickEvent(QMouseEvent*) override {reset();}
    void mouseMoveEvent(QMouseEvent* e) override {cursorX=e->pos().x();update();}
    void leaveEvent(QEvent*) override {cursorX=-1;update();}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(),Qt::white);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor("#40556a"));
        QRectF box=chart();
        double xmin=INFINITY,xmax=-INFINITY,ymin=INFINITY,ymax=-INFINITY;
        std::vector<std::pair<QColor,QPolygonF>> curves;
        for(const auto& s:traces){
            if(!s.visible) continue;
            QPolygonF curve;
            double low=INFINITY,high=-INFINITY;
            int index=0;
            for(const auto& row:s.rows){
                double x=s.x<0?index:row[s.x],y=row[s.y];
                ++index;
                if(!std::isfinite(x)||!std::isfinite(y)) continue;
                curve.append(QPointF(x,y));
                low=std::min(low,y);high=std::max(high,y);
                xmin=std::min(xmin,x);xmax=std::max(xmax,x);
            }
            if(curve.size()<2) continue;
            for(auto& pt:curve){
                if(normalized) pt.setY(high==low?0:(pt.y()-low)/(high-low));
                ymin=std::min(ymin,pt.y());ymax=std::max(ymax,pt.y());
            }
            curves.emplace_back(s.color,std::move(curve));
        }
        if(curves.empty()){
            p.drawText(rect(),Qt::AlignCenter,traces.empty()?"Drop TXT or CSV spectra here":"Check visible traces and column choices");
            return;
        }
        if(!zoomed){left=xmin;right=xmax;}
        if(left==right){left-=1;right+=1;}
        double pad=ymin==ymax?1:(ymax-ymin)*0.06;
        ymin-=pad;ymax+=pad;
        p.drawText(18,24,normalized?"Normalized intensity":"Intensity");
        p.drawText(QRectF(box.left(),box.bottom()+30,box.width(),26),Qt::AlignCenter,"X / sample index");
        for(int i=0;i<=5;i++){
            double f=i/5.,x=box.left()+f*box.width(),y=box.bottom()-f*box.height();
            p.setPen(QColor("#e0e7ed"));
            p.drawLine(QPointF(box.left(),y),QPointF(box.right(),y));
            p.setPen(QColor("#40556a"));
            p.drawText(QRectF(0,y-11,84,22),Qt::AlignRight|Qt::AlignVCenter,QString::number(ymin+f*(ymax-ymin),'g',5));
            p.drawText(QRectF(x-37,box.bottom()+4,74,22),Qt::AlignCenter,QString::number(left+f*(right-left),'g',6));
        }
        p.save();p.setClipRect(box);
        for(auto& [color,curve]:curves){
            for(auto& pt:curve)
                pt=QPointF(box.left()+(pt.x()-left)*box.width()/(right-left),
                           box.bottom()-(pt.y()-ymin)*box.height()/(ymax-ymin));
            p.setPen(QPen(color,1.6));p.drawPolyline(curve);
        }
        if(anchor>=0) p.fillRect(QRectF(anchor,box.top(),cursorX-anchor,box.height()).normalized(),QColor(0,135,130,40));
        p.restore();
        if(cursorX>=box.left()&&cursorX<=box.right()){
            p.drawText(width()-210,24,QString("X = %1").arg(fromPixel(cursorX),0,'g',8));
            p.setPen(QPen(Qt::gray,1,Qt::DashLine));
            p.drawLine(cursorX,int(box.top()),cursorX,int(box.bottom()));
        }
    }
};

class Viewer : public QWidget {
    Plot *plot=new Plot;
    QListWidget *list=new QListWidget;
    QComboBox *x=new QComboBox,*y=new QComboBox;
    QSpinBox *skip=new QSpinBox;
    QLabel *info=new QLabel;
    void load(const QStringList& paths){
        for(const auto& path:paths){
            QFile file(path);
            if(!file.open(QIODevice::ReadOnly)){QMessageBox::warning(this,"Open",file.errorString());continue;}
            auto bytes=file.readAll();
            if(bytes.startsWith("\xef\xbb\xbf")) bytes.remove(0,3);
            auto rows=parse(bytes.toStdString(),skip->value());
            if(rows.size()<2){QMessageBox::warning(this,"Import","No usable numeric table in "+path);continue;}
            int n=int(rows.front().size());
            auto color=QColor::fromHsv((175+137*list->count())%360,205,165);
            QString name=QFileInfo(path).fileName();
            plot->traces.push_back({name,std::move(rows),n>1?0:-1,n>1?1:0,color});
            auto item=new QListWidgetItem(name,list);
            item->setForeground(color);item->setToolTip(path);item->setCheckState(Qt::Checked);
            list->setCurrentItem(item);
        }
        plot->reset();
    }
    void dragEnterEvent(QDragEnterEvent* e) override {if(e->mimeData()->hasUrls()) e->acceptProposedAction();}
    void dropEvent(QDropEvent* e) override {
        QStringList paths;
        for(auto url:e->mimeData()->urls()) if(url.isLocalFile()) paths<<url.toLocalFile();
        load(paths);e->acceptProposedAction();
    }
public:
    Viewer(){
        setWindowTitle("Spectra");setAcceptDrops(true);resize(1080,650);
        auto layout=new QHBoxLayout(this);
        auto side=new QVBoxLayout;
        layout->addLayout(side);layout->addWidget(plot,1);
        auto openButton=new QPushButton("Open spectra…");
        openButton->setShortcut(QKeySequence::Open);
        auto normalize=new QCheckBox("Min–max normalization");
        auto reset=new QPushButton("Reset zoom");
        auto save=new QPushButton("Save plot as PNG…");
        auto clear=new QPushButton("Clear all");
        skip->setRange(0,1000000);
        side->addWidget(openButton);side->addWidget(new QLabel("Skip lines on next import"));
        side->addWidget(skip);side->addWidget(list);side->addWidget(info);
        side->addWidget(new QLabel("X column"));side->addWidget(x);
        side->addWidget(new QLabel("Y column"));side->addWidget(y);
        side->addWidget(normalize);side->addWidget(reset);side->addWidget(save);side->addWidget(clear);
        side->addWidget(new QLabel("Drag to zoom · Double-click to fit"));
        connect(openButton,&QPushButton::clicked,this,[this]{
            load(QFileDialog::getOpenFileNames(this,"Open spectra",QString(),"Spectra (*.txt *.csv *.tsv *.dat *.asc);;All files (*)"));
        });
        connect(list,&QListWidget::currentRowChanged,this,[this](int i){
            QSignalBlocker bx(x),by(y);x->clear();y->clear();info->clear();
            if(i<0)return;
            const auto& s=plot->traces.at(i);
            info->setText(QString::number(int(s.rows.size()))+" numeric rows");
            x->addItem("Sample index");
            for(int j=0;j<int(s.rows.front().size());++j){
                auto title=QString("Column %1").arg(j+1);
                x->addItem(title);y->addItem(title);
            }
            x->setCurrentIndex(s.x+1);y->setCurrentIndex(s.y);
        });
        connect(list,&QListWidget::itemChanged,this,[this](QListWidgetItem* item){
            plot->traces.at(list->row(item)).visible=item->checkState()==Qt::Checked;plot->reset();
        });
        auto change=[this](int){
            if(list->currentRow()<0)return;
            auto& s=plot->traces.at(list->currentRow());
            s.x=x->currentIndex()-1;s.y=y->currentIndex();plot->reset();
        };
        connect(x,&QComboBox::currentIndexChanged,this,change);
        connect(y,&QComboBox::currentIndexChanged,this,change);
        connect(normalize,&QCheckBox::toggled,this,[this](bool on){plot->normalized=on;plot->update();});
        connect(reset,&QPushButton::clicked,plot,&Plot::reset);
        connect(clear,&QPushButton::clicked,this,[this]{list->clear();plot->traces.clear();plot->reset();});
        connect(save,&QPushButton::clicked,this,[this]{
            auto path=QFileDialog::getSaveFileName(this,"Export","Spectrum.png","PNG (*.png)");
            if(!path.isEmpty()&&!plot->grab().save(path,"PNG")) QMessageBox::warning(this,"Export","Could not save PNG");
        });
    }
};
int main(int argc,char** argv){
    QApplication app(argc,argv);
    std::setlocale(LC_NUMERIC,"C");
    Viewer viewer;viewer.show();return app.exec();
}
