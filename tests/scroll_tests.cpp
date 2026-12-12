#include "../src/core/ScrollStep.h"
#include "../src/core/WallFlowStore.h"
#include "../src/widgets/ScrollStepDialog.h"
#include "../src/pages/WallFlowPage.h"
#include "../src/Theme.h"
#include "../src/themes/TealGold.h"
#include "../src/UiLanguage.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <iostream>
#include <stdexcept>

int checks=0;
void check(bool ok,const char *name){++checks;if(!ok)throw std::runtime_error(name);}
struct Fake {
    ScrollStep::Hooks h;
    bool stopped=false,roleExists=true,captureOk=true,commandOk=true;
    int seenAfter=-1,visibleChecks=0,sizeReads=0,stopAfter=-1;
    QList<QStringList> commands;QList<double> sleeps;
    Fake(){
        h.stopped=[this](){return stopped;};
        h.screenSize=[this](){++sizeReads;return captureOk?QSize(1280,720):QSize();};
        h.hasRole=[this](const QString &){return roleExists;};
        h.visible=[this](const QString &,const QSize &)->std::optional<bool>{++visibleChecks;if(!captureOk)return std::nullopt;return seenAfter>=0&&commands.size()>=seenAfter;};
        h.command=[this](const QStringList &args){commands<<args;if(stopAfter>=0&&commands.size()>=stopAfter)stopped=true;return commandOk;};
        h.sleep=[this](double seconds){sleeps<<seconds;return !stopped;};h.log=[](const QString &){};
    }
};
void coreTests(){
    QString error;ScrollStep s;QPoint a,b;
    check(ScrollStep::parse({{"action","SWIPE_UP"},{"value",2}},&s,&error),"legacy up parses");
    check(s.coordinates({1920,1080},&a,&b)&&a==QPoint(960,724)&&b==QPoint(960,292),"legacy up path retained");
    check(ScrollStep::parse({{"action","SWIPE_DOWN"},{"value","2.9"}},&s)&&s.count==2&&s.direction=="DOWN","legacy string count truncates");
    check(ScrollStep::parse({{"action","SWIPE_DOWN"},{"value",90}},&s)&&s.count==50,"legacy upper count clamp");
    check(ScrollStep::parse({{"action","SWIPE_UP"},{"value",0}},&s)&&s.count==1,"legacy lower count clamp");
    auto scroll=WallFlowStore::defaults().at(3).toObject();
    check(ScrollStep::parse(scroll,&s)&&s.coordinates({1280,720},&a,&b)&&a==QPoint(640,533)&&b==QPoint(640,266),"wall 720p path");
    check(s.coordinates({1920,1080},&a,&b)&&a==QPoint(960,799)&&b==QPoint(960,400),"wall 1080p path");
    check(ScrollStep::parse(s.toJson(),&s)&&s.count==10&&s.settleMs==1200&&s.untilRole=="wall_item","scroll settings roundtrip");
    for(const auto &bad:QList<QPair<QString,QJsonValue>>{{"distance_percent",90},{"direction","DIAGONAL"},{"duration_ms",1},{"count",2.5},{"x_percent","bad"},{"until_role",17}}){auto v=scroll;v[bad.first]=bad.second;check(!ScrollStep::parse(v,&s),"invalid scroll rejected");}
    ScrollStep horizontal;horizontal.x=80;horizontal.y=40;horizontal.direction="LEFT";horizontal.distance=50;horizontal.count=2;
    check(horizontal.coordinates({1000,500},&a,&b)&&a==QPoint(800,200)&&b==QPoint(300,200),"horizontal distance uses width");
    horizontal.x=0;horizontal.direction="RIGHT";horizontal.distance=100;
    check(horizontal.coordinates({1000,500},&a,&b)&&b.x()==999,"edge within final pixel");
    check(!horizontal.coordinates({},&a,&b),"invalid screen size rejected");
    for(int foundAt:{0,3,10}){Fake f;f.seenAfter=foundAt;check(ScrollStep::run(scroll,f.h,&error)&&f.commands.size()==foundAt&&f.visibleChecks==foundAt+1,"target checked initially and through final scroll");if(foundAt>0)check(f.commands[0]==QStringList{"shell","input","swipe","640","533","640","266","500"},"ADB exact path and duration");}
    {Fake f;check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.size()==10&&f.visibleChecks==11,"missing target bounded to ten gestures");}
    {Fake f;f.roleExists=false;check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.isEmpty()&&f.sizeReads==0,"unmapped role prevents scrolling");}
    {Fake f;f.captureOk=false;check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.isEmpty(),"capture failure prevents scrolling");}
    {Fake f;f.h.visible=[](const QString &,const QSize &)->std::optional<bool>{return std::nullopt;};check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.isEmpty(),"capture or resolution change stops");}
    {Fake f;f.commandOk=false;check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.size()==1&&f.sleeps.isEmpty(),"ADB failure stops immediately");}
    {Fake f;f.stopAfter=1;check(!ScrollStep::run(scroll,f.h,&error)&&f.commands.size()==1,"Stop interrupts repeats");}
    {Fake f;f.stopped=true;check(!ScrollStep::run(scroll,f.h,&error)&&f.sizeReads==0,"stopped runner does no capture");}
    {Fake f;check(ScrollStep::run(horizontal.toJson(),f.h,&error)&&f.commands.size()==2&&f.visibleChecks==0&&f.sleeps.size()==2,"fixed repeat has no visual scans");}
    {Fake f;check(ScrollStep::run({{"action","SWIPE_UP"},{"value",2}},f.h,&error)&&f.sleeps.size()==1,"legacy pause retained");}
}
void wallSequenceTests(){
    const auto steps=WallFlowStore::defaults();QString error;
    auto legacy=steps;while(legacy.size()>4)legacy.removeLast();
    const auto migrated=WallFlowStore::upgraded({{"version",2},{"custom","keep"},{"steps",legacy}});
    check(migrated["version"]==3&&migrated["custom"]=="keep"&&migrated["steps"]==steps,"old flow receives selection then optional close");
    check(WallFlowStore::upgraded(migrated)==migrated,"migration does not duplicate steps");
    auto empty=WallFlowStore::upgraded({{"version",1},{"steps",QJsonArray{}}});
    check(empty["steps"].toArray().isEmpty(),"disabled legacy flow remains disabled");
    auto customized=migrated;auto customSteps=steps;customSteps.removeAt(6);customized["steps"]=customSteps;
    check(WallFlowStore::upgraded(customized)==customized,"deleted optional close is not silently restored");
    auto bad=steps;auto select=bad[4].toObject();select["skippable"]=true;bad[4]=select;
    check(!WallFlowStore::validate(bad),"Wall selection cannot be optional");
    bad=steps;bad.removeAt(4);check(!WallFlowStore::validate(bad),"Wall selection mandatory");
    bad=steps;bad.insert(4,steps[4]);check(!WallFlowStore::validate(bad),"duplicate Wall selection rejected");
    bad=steps;bad.removeAt(0);bad.append(QJsonObject{{"action","CHECK_WORKER"}});
    check(!WallFlowStore::validate(bad),"late worker check cannot authorize selection");
    using R=WallFlowStore::StepResult;
    for (auto outcome:{R::Success,R::Missing,R::Failed}) {
        QStringList executed;WallFlowStore::Hooks h;h.stopped=[](){return false;};
        h.execute=[&](const QJsonObject &s){const auto role=s["role"].toString();executed<<s["action"].toString()+":"+role;return role=="close_popup"?outcome:R::Success;};
        const bool ok=WallFlowStore::run(steps,h,&error);
        check(ok==(outcome!=R::Failed),"optional absence skips; capture/ADB failure stops");
        check(executed.count("CLICK_ROLE:wall_item")==1&&executed.indexOf("CLICK_ROLE:close_popup")>executed.indexOf("CLICK_ROLE:wall_item"),"wall selected once before close");
        check(executed.last()==(ok?"WAIT:":"CLICK_ROLE:close_popup"),"no later actions after close failure");
    }
    for(const auto &missing:QStringList{"builder","wall_item","CHECK_WORKER"}) {
        QStringList executed;WallFlowStore::Hooks h;h.stopped=[](){return false;};
        h.execute=[&](const QJsonObject &s){executed<<s["role"].toString();return s["role"]==missing||s["action"]==missing?R::Missing:R::Success;};
        check(!WallFlowStore::run(steps,h,&error)&&!executed.contains("close_popup"),"required failure cannot close or upgrade");
    }
    bool stop=false;int count=0;WallFlowStore::Hooks h;h.stopped=[&](){return stop;};h.execute=[&](const QJsonObject &s){++count;if(s["role"]=="wall_item")stop=true;return R::Success;};
    check(!WallFlowStore::run(steps,h,&error)&&count==5,"Stop after selection prevents popup click");
}
void storageTests(const QString &path){
    QString error;auto root=WallFlowStore::load(path,&error);check(error.isEmpty()&&root["steps"].toArray().size()==8,"missing wall file uses defaults");check(!QFile::exists(path),"load does not write user data");
    root["unknown"]="keep";auto steps=root["steps"].toArray();auto scroll=steps[3].toObject();scroll["x_percent"]=61;scroll["extra"]="keep";steps.replace(3,scroll);root["steps"]=steps;
    check(WallFlowStore::save(path,root,&error),"save wall flow");check(WallFlowStore::load(path)==root,"wall file exact roundtrip");
    auto original=root;root["steps"]=QJsonArray();check(WallFlowStore::save(path,root)&&WallFlowStore::load(path)["steps"].toArray().isEmpty(),"empty flow does not restore defaults");
    auto bad=root;bad["steps"]=QJsonArray{QJsonObject{{"action","RUN_FLOW"}}};check(!WallFlowStore::save(path,bad,&error)&&WallFlowStore::load(path)["steps"].toArray().isEmpty(),"invalid flow cannot overwrite data");
    QFile file(path);check(file.open(QIODevice::WriteOnly),"malformed fixture open");file.write("{broken");file.close();check(WallFlowStore::load(path,&error).isEmpty()&&!error.isEmpty(),"malformed file fails closed");check(WallFlowStore::save(path,original),"explicit repair saves");
}
template<class T>T *child(QObject *o,const char *name){auto *p=o->findChild<T *>(name);if(!p)throw std::runtime_error(name);return p;}
void uiTests(const QString &path,const QString &previews){
    QImage screen(1280,720,QImage::Format_RGB32);screen.fill(QColor("#E7F3E9"));auto capture=[&](QString *){return screen;};QStringList roles{"builder","wall_item","close_popup"};
    auto original=WallFlowStore::defaults().at(3).toObject();original["label"]="Keep label";original["unknown"]="keep";
    ScrollStepDialog dialog(original,roles,capture);dialog.setStyleSheet(Orbit::style(Theme::styleFor(true)+TealGold::stylesheet()));dialog.show();QApplication::processEvents();child<QPushButton>(&dialog,"ScrollCapture")->click();
    check(child<QLabel>(&dialog,"ScrollCoordinates")->text().contains("1280"),"actual pixel preview");auto *buttons=dialog.findChild<QDialogButtonBox *>();check(buttons!=nullptr,"Save and Cancel present");
    child<QDoubleSpinBox>(&dialog,"ScrollDistance")->setValue(90);check(!buttons->button(QDialogButtonBox::Save)->isEnabled(),"invalid path disables Save");
    child<QDoubleSpinBox>(&dialog,"ScrollDistance")->setValue(30);child<QDoubleSpinBox>(&dialog,"ScrollX")->setValue(62);child<QSpinBox>(&dialog,"ScrollDuration")->setValue(850);child<QSpinBox>(&dialog,"ScrollCount")->setValue(4);child<QSpinBox>(&dialog,"ScrollSettle")->setValue(750);QApplication::processEvents();
    check(buttons->button(QDialogButtonBox::Save)->isEnabled(),"valid path enables Save");check(dialog.findChild<QScrollArea *>()->horizontalScrollBar()->maximum()==0,"editor no horizontal clipping");check(dialog.grab().save(previews+"/scroll_editor.png"),"save native editor preview");
    buttons->button(QDialogButtonBox::Save)->click();auto edited=dialog.resultStep();check(edited["x_percent"]==62&&edited["distance_percent"]==30&&edited["duration_ms"]==850&&edited["count"]==4&&edited["settle_ms"]==750,"editor saves all values");check(edited["unknown"]=="keep"&&edited["label"]=="Keep label"&&edited["until_role"]=="wall_item","editor preserves metadata");
    ScrollStepDialog cancel(original,roles,capture);cancel.reject();check(cancel.resultStep().isEmpty(),"Cancel returns no changes");
    WallFlowPage page(path,roles,capture);page.setStyleSheet(Orbit::style(Theme::styleFor(true)+TealGold::stylesheet()));page.resize(570,380);page.show();QApplication::processEvents();auto *tree=child<QTreeWidget>(&page,"WallSteps");check(tree->topLevelItemCount()==8,"wall rows load");
    tree->setCurrentItem(tree->topLevelItem(6));
    QTimer::singleShot(0,[&](){auto *d=qobject_cast<QDialog *>(QApplication::activeModalWidget());check(d&&d->objectName()=="WallActionDialog","optional close editor opens");check(child<QCheckBox>(d,"WallOptional")->isChecked(),"optional value restored");d->accept();});
    child<QPushButton>(&page,"WallEdit")->click();check(WallFlowStore::load(path)["steps"].toArray()[6].toObject()["skippable"].toBool(),"editing close retains optional flag");
    tree->setCurrentItem(tree->topLevelItem(3));child<QPushButton>(&page,"WallUp")->click();check(WallFlowStore::load(path)["steps"].toArray()[2].toObject()["action"]=="SCROLL","move up persists");child<QPushButton>(&page,"WallDown")->click();check(WallFlowStore::load(path)["steps"].toArray()[3].toObject()["action"]=="SCROLL","move down persists");
    QTimer::singleShot(0,[&](){auto *d=qobject_cast<QDialog *>(QApplication::activeModalWidget());check(d&&d->objectName()=="ScrollStepDialog","Wall Edit opens scroll dialog");child<QDoubleSpinBox>(d,"ScrollX")->setValue(64);d->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();});child<QPushButton>(&page,"WallEdit")->click();check(WallFlowStore::load(path)["steps"].toArray()[3].toObject()["x_percent"]==64,"Wall Edit persists");
    page.setRuntimeRunning(true);check(!child<QPushButton>(&page,"WallAdd")->isEnabled()&&!child<QPushButton>(&page,"WallDelete")->isEnabled(),"editing locked running");page.setRuntimeRunning(false);check(child<QPushButton>(&page,"WallAdd")->isEnabled()&&child<QPushButton>(&page,"WallDelete")->isEnabled(),"editing unlocked after Stop");
    check(tree->horizontalScrollBar()->maximum()==0,"wall list compact width");check(page.grab().save(previews+"/wall_flow.png"),"save native wall preview");tree->setCurrentItem(tree->topLevelItem(1));child<QPushButton>(&page,"WallDelete")->click();check(WallFlowStore::load(path)["steps"].toArray().size()==7,"delete selected only");check(WallFlowStore::load(path)["unknown"]=="keep","root metadata retained");
}
int main(int argc,char **argv){QApplication app(argc,argv);app.setStyle("Fusion");QTemporaryDir temp;UiLanguage::initialize(temp.path());UiLanguage::install(&app);app.setPalette(Theme::palette());QString out=argc>1?QString::fromLocal8Bit(argv[1]):temp.path()+"/preview";QDir().mkpath(out);
try{coreTests();wallSequenceTests();storageTests(temp.path()+"/wall.json");uiTests(temp.path()+"/wall.json",out);UiLanguage::setCurrent(UiLanguage::Language::English);check(UiLanguage::translate("Flow Wall")=="Wall Flow"&&UiLanguage::translate("Panjang scroll")=="Scroll distance"&&UiLanguage::translate("Simpan")=="Save"&&UiLanguage::translate("Batal")=="Cancel"&&UiLanguage::translate("Hapus")=="Delete","English labels");std::cout<<"PASS "<<checks<<" checks\n";return 0;}catch(const std::exception &e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";return 1;}}
