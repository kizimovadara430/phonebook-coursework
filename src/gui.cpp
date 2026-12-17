#include "postgres.h"
#include <QtWidgets>
#include "ui_Directory.h"
#include "ui_Editor.h"
#include <memory>
#include <stdexcept>

static QString qs(const std::string& s) { return QString::fromStdString(s); }
class ContactDialog : public QDialog {
    Ui::Editor ui;
    void append(Phone p={"рабочий",""}) {
        int i=ui.phones->rowCount();
        ui.phones->insertRow(i);
        ui.phones->setRowHeight(i,40);
        auto type=new QComboBox;
        type->addItems({"рабочий","домашний","служебный"});
        type->setCurrentText(qs(p.type));
        ui.phones->setCellWidget(i,0,type);
        auto number=new QLineEdit(qs(p.number));
        number->setPlaceholderText("+7(812)123-45-67");
        ui.phones->setCellWidget(i,1,number);
        ui.phones->setCurrentCell(i,1);
        connect(number,&QLineEdit::textEdited,this,[this,number]{
            ui.phones->setCurrentCell(ui.phones->indexAt(number->pos()).row(),1);
        });
    }
public:
    Contact resultContact;
    ContactDialog(QWidget* parent,const Contact& c):QDialog(parent) {
        ui.setupUi(this);
        resize(480,540);
        ui.first->setText(qs(c.first)); ui.last->setText(qs(c.last));
        ui.middle->setText(qs(c.middle)); ui.address->setText(qs(c.address));
        ui.birth->setText(qs(c.birth)); ui.email->setText(qs(c.email));
        ui.phones->setColumnWidth(0,160);
        for(auto& p:c.phones) append(p);
        if(c.phones.empty()) append();
        connect(ui.plus,&QPushButton::clicked,this,[this]{append();});
        connect(ui.minus,&QPushButton::clicked,this,[this]{ui.phones->removeRow(ui.phones->currentRow());});
        connect(ui.cancelBtn,&QPushButton::clicked,this,&QDialog::reject);
        connect(ui.saveBtn,&QPushButton::clicked,this,[this]{
            auto get=[](QLineEdit* e){return e->text().toStdString();};
            Contact candidate{get(ui.first),get(ui.last),get(ui.middle),get(ui.address),get(ui.birth),get(ui.email),{}};
            for(int i=0;i<ui.phones->rowCount();++i) {
                auto type=qobject_cast<QComboBox*>(ui.phones->cellWidget(i,0));
                auto number=qobject_cast<QLineEdit*>(ui.phones->cellWidget(i,1));
                candidate.phones.push_back({type->currentText().toStdString(),get(number)});
            }
            try {
                Validator::check(candidate);
                resultContact=candidate;
                accept();
            } catch(const std::exception& e) { QMessageBox::warning(this,"Проверьте данные",qs(e.what())); }
        });
    }
};

class MainWindow : public QWidget {
    Ui::Directory ui;
    PhoneBook& book;
    std::vector<size_t> ids;
    int field=0;
    bool desc=false;
    QString mode;
    void refresh() {
        ids=book.find(ui.search->text().toStdString(),field,desc);
        ui.grid->clearSelection();
        ui.grid->setCurrentCell(-1,-1);
        ui.grid->setRowCount(int(ids.size()));
        for(int i=0;i<int(ids.size());++i) {
            int col=0;
            for(auto& s:book.at(ids[i]).fields()) {
                auto cell=new QTableWidgetItem(qs(s));
                cell->setToolTip(qs(s));
                ui.grid->setItem(i,col++,cell);
            }
        }
        ui.grid->horizontalHeader()->setSortIndicator(field,desc?Qt::DescendingOrder:Qt::AscendingOrder);
        ui.grid->resizeRowsToContents();
        ui.status->setText(mode+"   •   Записей: "+QString::number(int(ids.size())));
    }
    void change(int action) {
        int row=ui.grid->currentRow();
        if(action && (row<0 || ui.grid->selectedItems().isEmpty())) {
            QMessageBox::information(this,"Контакты","Выберите строку"); return;
        }
        try {
            size_t id=action?ids.at(row):0;
            Contact c=action?book.at(id):Contact{};
            if(action==2) {
                if(QMessageBox::question(this,"Удаление","Удалить контакт "+qs(c.last)+" "+qs(c.first)+"?",
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
                book.remove(id);
            } else {
                ContactDialog dlg(this,c);
                if(dlg.exec()!=QDialog::Accepted) return;
                if(action) book.edit(id,dlg.resultContact);
                else book.add(dlg.resultContact);
            }
            refresh();
        } catch(const std::exception& e) { QMessageBox::critical(this,"Ошибка сохранения",qs(e.what())); }
    }
public:
    MainWindow(PhoneBook& b,QString source):book(b),mode(source) {
        ui.setupUi(this);
        resize(1120,480);
        int widths[]={115,90,120,165,145,165};
        for(int i=0;i<6;++i) ui.grid->setColumnWidth(i,widths[i]);
        auto h=ui.grid->horizontalHeader();
        h->setSectionsClickable(true);
        h->setSortIndicatorShown(true);
        connect(h,&QHeaderView::sectionClicked,this,[this](int col){
            desc=field==col?!desc:false; field=col; refresh();
        });
        connect(ui.search,&QLineEdit::textChanged,this,[this]{refresh();});
        connect(ui.addBtn,&QPushButton::clicked,this,[this]{change(0);});
        connect(ui.editBtn,&QPushButton::clicked,this,[this]{change(1);});
        connect(ui.delBtn,&QPushButton::clicked,this,[this]{change(2);});
        connect(ui.grid,&QTableWidget::cellDoubleClicked,this,[this]{change(1);});
        refresh();
    }
};
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QApplication::setStyle("Fusion");
    try {
        QSettings cfg(QCoreApplication::applicationDirPath()+"/config.ini",QSettings::IniFormat);
        QString mode=cfg.value("storage","file").toString();
        std::unique_ptr<Storage> store;
        if(mode=="postgres") store=std::make_unique<PostgresStorage>();
        else if(mode=="file") store=std::make_unique<FileStorage>("contacts.db");
        else throw std::runtime_error("Допустимые режимы: file, postgres");
        PhoneBook book(*store);
        MainWindow window(book,mode=="file"?"Файл":"PostgreSQL");
        window.show();
        if(app.arguments().contains("--smoke")) QTimer::singleShot(200,[]{QCoreApplication::quit();});
        return app.exec();
    } catch(const std::exception& e) {
        QMessageBox::critical(nullptr,"Не удалось открыть справочник",qs(e.what())); return 1;
    }
}
