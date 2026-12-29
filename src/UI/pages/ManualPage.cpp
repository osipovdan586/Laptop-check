#include "UI/pages/ManualPage.h"

#include "ManualDiagnostics/ManualDiagnostics.h"
#include "UI/widgets/AudioProbe.h"
#include "UI/widgets/CameraPreview.h"
#include "UI/widgets/DisplayTestWindow.h"
#include "UI/widgets/GradeBar.h"
#include "UI/widgets/KeyboardWidget.h"
#include "UI/widgets/TouchpadPad.h"
#include "i18n/I18n.h"

#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace lc {
namespace {

QString manualStorePath()
{
    return ManualDiagnostics::persistFilePath();
}

QLabel *muted(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("Muted"));
    label->setWordWrap(true);
    return label;
}

QString yesNo(bool value)
{
    return value ? I18n::t("Yes") : I18n::t("No");
}

QString portStateNotChecked()
{
    return I18n::t("Not checked");
}

QString portStateOk()
{
    return I18n::t("OK");
}

QString portStateIssue()
{
    return I18n::t("Issue");
}

QString cyclePortState(const QString &current)
{
    if (current == portStateOk()) {
        return portStateIssue();
    }
    if (current == portStateIssue()) {
        return portStateNotChecked();
    }
    return portStateOk();
}

} // namespace

ManualPage::ManualPage(DiagnosticEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_engine(engine)
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(16);

    auto *side = new QFrame;
    side->setObjectName(QStringLiteral("Card"));
    side->setFixedWidth(280);
    auto *sideLayout = new QVBoxLayout(side);
    auto *sideTitle = new QLabel(I18n::t("Manual checks"));
    sideTitle->setStyleSheet(QStringLiteral("font-size:16px; font-weight:650;"));
    m_list = new QListWidget;
    sideLayout->addWidget(sideTitle);
    sideLayout->addWidget(muted(I18n::t("You can skip and return. NOT TESTED is not treated as GOOD.")));
    sideLayout->addWidget(m_list, 1);

    auto *main = new QWidget;
    auto *mainLayout = new QVBoxLayout(main);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    auto *header = new QHBoxLayout;
    auto *back = new QPushButton(I18n::t("Back to sections"));
    m_title = new QLabel;
    m_title->setObjectName(QStringLiteral("PageTitle"));
    auto *report = new QPushButton(I18n::t("Go to report"));
    report->setObjectName(QStringLiteral("Primary"));
    header->addWidget(back);
    header->addSpacing(12);
    header->addWidget(m_title, 1);
    header->addWidget(report);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *host = new QWidget;
    auto *hostLayout = new QVBoxLayout(host);
    m_body = new QLabel;
    m_body->setWordWrap(true);
    m_body->setTextFormat(Qt::RichText);
    m_interactiveLayout = new QVBoxLayout;
    m_notes = new QPlainTextEdit;
    m_notes->setPlaceholderText(I18n::t("Additional comments for this check"));
    m_notes->setFixedHeight(90);
    m_grades = new GradeBar;
    hostLayout->addWidget(m_body);
    hostLayout->addLayout(m_interactiveLayout);
    hostLayout->addWidget(muted(I18n::t("User grades are subjective and are not hardware diagnostics.")));
    hostLayout->addWidget(m_notes);
    hostLayout->addWidget(m_grades);
    hostLayout->addStretch();
    scroll->setWidget(host);

    auto *footer = new QHBoxLayout;
    auto *prev = new QPushButton(I18n::t("Previous"));
    auto *next = new QPushButton(I18n::t("Next"));
    next->setObjectName(QStringLiteral("Primary"));
    footer->addWidget(prev);
    footer->addStretch();
    footer->addWidget(next);

    mainLayout->addLayout(header);
    mainLayout->addWidget(scroll, 1);
    mainLayout->addLayout(footer);

    root->addWidget(side);
    root->addWidget(main, 1);

    connect(back, &QPushButton::clicked, this, &ManualPage::backRequested);
    connect(report, &QPushButton::clicked, this, &ManualPage::reportRequested);
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0) {
            return;
        }
        const auto tests = m_engine->visibleManualTests();
        if (row < tests.size()) {
            showTest(tests.at(row).id);
        }
    });
    connect(m_grades, &GradeBar::gradeChosen, this, &ManualPage::applyGrade);
    connect(prev, &QPushButton::clicked, this, [this]() {
        const auto tests = m_engine->visibleManualTests();
        QString prevId;
        for (int i = 0; i < tests.size(); ++i) {
            if (tests[i].id == m_currentId && i > 0) {
                prevId = tests[i - 1].id;
                break;
            }
        }
        if (!prevId.isEmpty()) {
            showTest(prevId);
            refreshList();
        }
    });
    connect(next, &QPushButton::clicked, this, [this]() {
        const auto tests = m_engine->visibleManualTests();
        QString nextId;
        for (int i = 0; i < tests.size(); ++i) {
            if (tests[i].id == m_currentId && i + 1 < tests.size()) {
                nextId = tests[i + 1].id;
                break;
            }
        }
        if (nextId.isEmpty()) {
            emit reportRequested();
            return;
        }
        showTest(nextId);
        refreshList();
    });
}

void ManualPage::loadPersistedResults()
{
    QFile file(manualStorePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) {
        return;
    }
    for (const QJsonValue &value : document.array()) {
        const QJsonObject object = value.toObject();
        const QString id = object.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || m_engine->session().result(id)) {
            continue;
        }
        const ManualTest test = ManualDiagnostics::testById(id);
        if (test.id.isEmpty()) {
            continue;
        }
        ManualTestResult graded;
        graded.testId = id;
        graded.comment = object.value(QStringLiteral("comment")).toString();
        graded.completedAt = QDateTime::fromString(object.value(QStringLiteral("time")).toString(), Qt::ISODate);
        const QString grade = object.value(QStringLiteral("grade")).toString();
        if (grade == QStringLiteral("GOOD")) {
            graded.grade = ManualGrade::Good;
        } else if (grade == QStringLiteral("MEDIUM")) {
            graded.grade = ManualGrade::Medium;
        } else if (grade == QStringLiteral("BAD")) {
            graded.grade = ManualGrade::Bad;
        } else {
            graded.grade = ManualGrade::NotTested;
        }
        m_engine->session().storeResult(ManualDiagnostics::toResult(test, graded));
    }
}

void ManualPage::start(const QString &testId)
{
    loadPersistedResults();
    m_engine->reassess();
    refreshList();
    const auto tests = m_engine->visibleManualTests();
    QString id = testId;
    if (id.isEmpty() && !tests.isEmpty()) {
        id = tests.first().id;
    } else if (!id.isEmpty()) {
        bool visible = false;
        for (const ManualTest &test : tests) {
            if (test.id == id) {
                visible = true;
                break;
            }
        }
        if (!visible && !tests.isEmpty()) {
            id = tests.first().id;
        }
    }
    showTest(id);
}

void ManualPage::refreshList()
{
    const QString current = m_currentId;
    m_list->blockSignals(true);
    m_list->clear();
    int select = 0;
    int index = 0;
    for (const ManualTest &test : m_engine->visibleManualTests()) {
        const auto result = m_engine->session().result(test.id);
        const QString grade = result && result->userAssessed
            ? manualGradeLabel(result->manualGrade)
            : QStringLiteral("NOT TESTED");
        auto *item = new QListWidgetItem(QStringLiteral("%1\n%2").arg(test.title, grade));
        m_list->addItem(item);
        if (test.id == current) {
            select = index;
        }
        ++index;
    }
    if (m_list->count() > 0) {
        m_list->setCurrentRow(select);
    }
    m_list->blockSignals(false);
}

void ManualPage::showTest(const QString &id)
{
    const ManualTest test = ManualDiagnostics::testById(id);
    if (test.id.isEmpty()) {
        return;
    }
    m_currentId = id;
    m_title->setText(test.title);
    m_keyboard = nullptr;
    m_touchpad = nullptr;
    m_audio = nullptr;
    m_camera = nullptr;
    m_portButtons.clear();

    while (QLayoutItem *item = m_interactiveLayout->takeAt(0)) {
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    QString html = I18n::t("<b>What fault we look for</b><br>%1<br><br>"
                           "<b>Why it matters</b><br>%2<br><br>"
                           "<b>Instructions</b><ol>")
                       .arg(test.faultSought.toHtmlEscaped(), test.whyImportant.toHtmlEscaped());
    for (const QString &step : test.steps) {
        html += QStringLiteral("<li>%1</li>").arg(step.toHtmlEscaped());
    }
    html += I18n::t("</ol><b>What you should see</b><br>%1<br><br>"
                    "<b>Normal result</b><br>%2<br><br>"
                    "<b>Signs of a problem</b><br>%3")
                .arg(test.whatYouShouldSee.toHtmlEscaped(),
                     test.normalSigns.toHtmlEscaped(),
                     test.problemSigns.toHtmlEscaped());
    if (!test.extraNote.isEmpty()) {
        html += I18n::t("<br><br><b>Important</b><br>%1").arg(test.extraNote.toHtmlEscaped());
    }
    m_body->setText(html);
    m_interactiveLayout->addWidget(buildInteractive(test));

    const auto stored = m_engine->session().result(id);
    m_notes->setPlainText(stored ? stored->userNotes : QString());
    m_grades->setGrade(stored && stored->userAssessed ? stored->manualGrade : ManualGrade::NotTested);

    for (int i = 0; i < m_list->count(); ++i) {
        if (m_engine->visibleManualTests().value(i).id == id) {
            m_list->blockSignals(true);
            m_list->setCurrentRow(i);
            m_list->blockSignals(false);
            break;
        }
    }
}

QWidget *ManualPage::buildInteractive(const ManualTest &test)
{
    auto *box = new QFrame;
    box->setObjectName(QStringLiteral("Card"));
    auto *layout = new QVBoxLayout(box);

    if (test.interactiveKind == QStringLiteral("display")) {
        auto *open = new QPushButton(I18n::t("Open display test"));
        open->setObjectName(QStringLiteral("Primary"));
        layout->addWidget(muted(I18n::t("Fullscreen fields. Esc — exit. Left/right — change color.")));
        layout->addWidget(open);
        connect(open, &QPushButton::clicked, this, [this]() {
            if (m_displayWindow == nullptr) {
                m_displayWindow = new DisplayTestWindow;
            }
            m_displayWindow->showFullScreen();
            m_displayWindow->raise();
            m_displayWindow->activateWindow();
        });
    } else if (test.interactiveKind == QStringLiteral("keyboard")) {
        m_keyboard = new KeyboardWidget;
        layout->addWidget(muted(I18n::t(
            "Press physical keys. RU/EN should not interfere. "
            "If a key did not light up, click it on the layout (USER_REPORTED).")));
        layout->addWidget(m_keyboard);
        connect(m_keyboard, &KeyboardWidget::finished, this, [this]() {
            m_keyboard->stopCapture();
        });
    } else if (test.interactiveKind == QStringLiteral("touchpad")) {
        m_touchpad = new TouchpadPad;
        layout->addWidget(m_touchpad);
    } else if (test.interactiveKind == QStringLiteral("speakers")) {
        m_audio = new AudioProbe;
        layout->addWidget(muted(I18n::t("Try both channels, then left and right separately.")));
        layout->addWidget(m_audio);
    } else if (test.interactiveKind == QStringLiteral("microphone")) {
        m_audio = new AudioProbe;
        layout->addWidget(muted(I18n::t("Record a few words and play the recording back.")));
        layout->addWidget(m_audio);
    } else if (test.interactiveKind == QStringLiteral("camera")) {
        m_camera = new CameraPreview;
        layout->addWidget(m_camera);
    } else if (test.interactiveKind == QStringLiteral("ports")) {
        const QStringList ports = {
            I18n::t("USB left"), I18n::t("USB right"), QStringLiteral("USB-C"),
            I18n::t("HDMI / video out"), I18n::t("Audio jack"),
            I18n::t("Card reader"), QStringLiteral("Ethernet"), I18n::t("Charging port")
        };
        for (const QString &port : ports) {
            auto *row = new QHBoxLayout;
            auto *label = new QLabel(port);
            auto *button = new QPushButton(portStateNotChecked());
            button->setProperty("portName", port);
            button->setProperty("portState", portStateNotChecked());
            connect(button, &QPushButton::clicked, this, [button]() {
                const QString current = button->property("portState").toString();
                const QString next = cyclePortState(current);
                button->setProperty("portState", next);
                button->setText(next);
            });
            row->addWidget(label, 1);
            row->addWidget(button);
            layout->addLayout(row);
            m_portButtons << button;
        }
    } else {
        layout->addWidget(muted(I18n::t("Inspect visually. Set a grade after the instructions.")));
    }
    return box;
}

void ManualPage::collectInteractiveMetrics(ManualTestResult *result)
{
    if (m_keyboard != nullptr) {
        auto add = [&](const QString &key, const QString &label, const QString &value,
                       const QString &unit = {}, const QString &source = QStringLiteral("interactive keyboard test")) {
            Metric item;
            item.key = key;
            item.label = label;
            item.value = value;
            item.unit = unit;
            item.source = source;
            item.available = true;
            result->metrics << item;
        };
        add(QStringLiteral("layout"), I18n::t("Keyboard layout"), m_keyboard->layoutSummary());
        add(QStringLiteral("keys"), I18n::t("Layout coverage"),
            QString::number(m_keyboard->progressPercent()), QStringLiteral("%"));
        add(QStringLiteral("totalKeys"), I18n::t("Keys in layout"),
            QString::number(m_keyboard->totalCount()));
        add(QStringLiteral("automatic"), QStringLiteral("AUTOMATICALLY_DETECTED"),
            QString::number(m_keyboard->automaticCount()), {}, QStringLiteral("AUTOMATICALLY_DETECTED"));
        add(QStringLiteral("userReported"), QStringLiteral("USER_REPORTED"),
            QString::number(m_keyboard->userReportedCount()), {}, QStringLiteral("USER_REPORTED"));
        add(QStringLiteral("notTested"), I18n::t("Not tested"),
            QString::number(m_keyboard->notTestedCount()));
        add(QStringLiteral("problematic"), I18n::t("Problematic"),
            QString::number(m_keyboard->problematicCount()));
        result->interactiveUsed = true;
    }
    if (m_touchpad != nullptr) {
        auto add = [&](const QString &key, const QString &label, bool value) {
            Metric item;
            item.key = key;
            item.label = label;
            item.value = yesNo(value);
            item.source = I18n::t("interactive touchpad test");
            item.available = true;
            result->metrics << item;
        };
        add(QStringLiteral("moved"), I18n::t("Cursor moved"), m_touchpad->moved());
        add(QStringLiteral("left"), I18n::t("Left click"), m_touchpad->leftClicked());
        add(QStringLiteral("right"), I18n::t("Right click"), m_touchpad->rightClicked());
        add(QStringLiteral("scroll"), I18n::t("Scroll"), m_touchpad->scrolled());
        result->interactiveUsed = true;
    }
    if (m_audio != nullptr) {
        Metric play;
        play.key = QStringLiteral("played");
        play.label = I18n::t("Test sound played");
        play.value = yesNo(m_audio->played());
        play.source = I18n::t("Qt Multimedia / Windows audio device");
        play.available = true;
        result->metrics << play;
        Metric rec;
        rec.key = QStringLiteral("recorded");
        rec.label = I18n::t("Microphone recording");
        rec.value = m_audio->recorded() ? I18n::t("present") : I18n::t("no");
        rec.source = QStringLiteral("Qt Multimedia QAudioSource");
        rec.available = m_audio->recorded();
        result->metrics << rec;
        result->interactiveUsed = m_audio->played() || m_audio->recorded();
    }
    if (m_camera != nullptr) {
        Metric cam;
        cam.key = QStringLiteral("preview");
        cam.label = I18n::t("Camera preview");
        cam.value = m_camera->started() ? I18n::t("started") : I18n::t("not started");
        cam.source = QStringLiteral("Qt Multimedia QCamera");
        cam.available = m_camera->started();
        result->metrics << cam;
        result->interactiveUsed = m_camera->started();
    }
    for (QPushButton *button : m_portButtons) {
        Metric item;
        item.key = QStringLiteral("port.") + button->property("portName").toString();
        item.label = button->property("portName").toString();
        item.value = button->property("portState").toString();
        item.source = I18n::t("manual port mark");
        item.available = item.value != portStateNotChecked();
        result->metrics << item;
        result->interactiveUsed = true;
    }
}

void ManualPage::applyGrade(ManualGrade grade)
{
    const ManualTest test = ManualDiagnostics::testById(m_currentId);
    if (test.id.isEmpty()) {
        return;
    }
    ManualTestResult graded;
    graded.testId = test.id;
    graded.grade = grade;
    graded.comment = m_notes->toPlainText();
    graded.completedAt = QDateTime::currentDateTime();
    collectInteractiveMetrics(&graded);

    DiagnosticSnapshot context;
    IDiagnosticModule *module = m_engine->registry().find(m_currentId);
    if (module == nullptr && (m_currentId == QStringLiteral("speakers") || m_currentId == QStringLiteral("microphone"))) {
        module = m_engine->registry().find(QStringLiteral("audio"));
    }
    if (module != nullptr && m_engine->session().hardware().collected) {
        context = module->collectFromHardware(m_engine->session().hardware());
        for (const Metric &item : context.metrics) {
            graded.metrics << item;
        }
    }

    const DiagnosticResult result = ManualDiagnostics::toResult(test, graded, context);
    m_engine->session().storeResult(result);
    m_engine->reassess();
    persistManualResults();
    m_grades->setGrade(grade);
    refreshList();

    if (grade != ManualGrade::NotTested) {
        const QString nextId = ManualDiagnostics::nextId(m_currentId);
        if (!nextId.isEmpty()) {
            showTest(nextId);
        }
    }
}

void ManualPage::persistManualResults() const
{
    QJsonArray array;
    for (const ManualTest &test : ManualDiagnostics::allTests()) {
        const auto result = m_engine->session().result(test.id);
        if (!result || !result->userAssessed) {
            continue;
        }
        QJsonObject object;
        object.insert(QStringLiteral("id"), test.id);
        object.insert(QStringLiteral("grade"), manualGradeLabel(result->manualGrade));
        object.insert(QStringLiteral("comment"), result->userNotes);
        object.insert(QStringLiteral("time"), result->completedAt.toString(Qt::ISODate));
        array.append(object);
    }
    QFile file(manualStorePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    }
}

} // namespace lc