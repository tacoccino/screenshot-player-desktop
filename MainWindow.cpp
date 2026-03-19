#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QKeyEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QFileInfo>
#include <QPixmap>
#include <QListWidgetItem>
#include <QStatusBar>
#include <QApplication>
#include <QScreen>
#include <QTimer>
#include <QDir>

// ── Constructor ───────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_appSettings("FrameVault", "FrameVault")
{
    setWindowTitle("FrameVault — Precision Capture");
    setMinimumSize(960, 600);
    setAcceptDrops(true);

    // Systems
    m_hotkeys   = new HotkeyManager(this);
    m_extractor = new FrameExtractor();
    m_ssManager = new ScreenshotManager(&m_ssSettings);

    buildUI();
    buildMenuBar();
    buildDockPanel();
    connectSignals();
    loadSettings();

    // Toast timer
    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    connect(m_toastTimer, &QTimer::timeout, this, &MainWindow::hideToast);

    // Restore window geometry
    if (m_appSettings.contains("geometry"))
        restoreGeometry(m_appSettings.value("geometry").toByteArray());
    else
        resize(1200, 720);
}

MainWindow::~MainWindow()
{
    delete m_extractor;
}

// ── UI Construction ───────────────────────────────────────────────────────

void MainWindow::buildUI()
{
    m_centralWidget = new QWidget(this);
    m_centralWidget->setStyleSheet("background: #0a0a0a;");
    setCentralWidget(m_centralWidget);

    auto *rootLayout = new QVBoxLayout(m_centralWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ── Video player ──────────────────────────────────────────────────────
    m_player = new VideoPlayer(this);
    m_player->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    rootLayout->addWidget(m_player, 1);

    // Drop hint overlay (shown when no file loaded)
    m_dropHint = new QLabel(m_player);
    m_dropHint->setText(
        "<div style='text-align:center; color:#2a2a2a; font-family:\"Courier New\";'>"
        "<div style='font-size:56px; margin-bottom:12px;'>▶</div>"
        "<div style='font-size:15px; letter-spacing:3px;'>DROP VIDEO HERE</div>"
        "<div style='font-size:11px; margin-top:8px; color:#1e1e1e;'>or use File → Open</div>"
        "<div style='font-size:10px; margin-top:16px; color:#1a1a1a;'>MP4 · MOV · MKV · WebM · AVI</div>"
        "</div>"
    );
    m_dropHint->setTextFormat(Qt::RichText);
    m_dropHint->setAlignment(Qt::AlignCenter);
    m_dropHint->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_dropHint->setGeometry(0, 0, 800, 450);

    // ── Timeline ──────────────────────────────────────────────────────────
    m_timeline = new TimelineWidget(this);
    rootLayout->addWidget(m_timeline);

    // ── Controls ──────────────────────────────────────────────────────────
    m_controls = new VideoControls(this);
    rootLayout->addWidget(m_controls);

    // ── Toast notification ────────────────────────────────────────────────
    m_toastLabel = new QLabel(this);
    m_toastLabel->setAlignment(Qt::AlignCenter);
    m_toastLabel->setFixedHeight(36);
    m_toastLabel->setVisible(false);
    m_toastLabel->raise();

    statusBar()->setStyleSheet(
        "QStatusBar { background: #0d0d0d; color: #444; font-family: 'Courier New'; font-size: 11px; border-top: 1px solid #1a1a1a; }"
    );
    statusBar()->showMessage("Ready · Drag a video file to get started");
}

void MainWindow::buildMenuBar()
{
    auto *mb = menuBar();
    mb->setStyleSheet(
        "QMenuBar { background: #0d0d0d; color: #888; font-size: 12px; border-bottom: 1px solid #1a1a1a; }"
        "QMenuBar::item:selected { background: #1e1e1e; color: #e8c547; }"
        "QMenu { background: #141414; color: #aaa; border: 1px solid #2a2a2a; }"
        "QMenu::item:selected { background: #1e1e1e; color: #e8c547; }"
    );

    // File
    auto *fileMenu = mb->addMenu("File");
    auto *openAct  = fileMenu->addAction("Open Video…");
    openAct->setShortcut(QKeySequence::Open);
    connect(openAct, &QAction::triggered, this, &MainWindow::openVideoFile);

    auto *subsAct  = fileMenu->addAction("Load Subtitles (.srt)…");
    connect(subsAct, &QAction::triggered, this, &MainWindow::openSubtitleFile);

    fileMenu->addSeparator();
    auto *quitAct  = fileMenu->addAction("Quit");
    quitAct->setShortcut(QKeySequence::Quit);
    connect(quitAct, &QAction::triggered, qApp, &QApplication::quit);

    // View
    auto *viewMenu  = mb->addMenu("View");
    auto *fsAct     = viewMenu->addAction("Toggle Fullscreen");
    fsAct->setShortcut(Qt::Key_F);
    connect(fsAct, &QAction::triggered, this, &MainWindow::toggleFullscreen);

    auto *subsToggle = viewMenu->addAction("Toggle Subtitles");
    subsToggle->setShortcut(Qt::Key_C);
    connect(subsToggle, &QAction::triggered, this, &MainWindow::toggleSubs);

    auto *dockToggle = viewMenu->addAction("Toggle Screenshot Panel");
    connect(dockToggle, &QAction::triggered, [this]{
        m_dock->setVisible(!m_dock->isVisible());
    });

    // Capture
    auto *capMenu  = mb->addMenu("Capture");
    auto *snapAct  = capMenu->addAction("Take Screenshot");
    snapAct->setShortcut(Qt::Key_S);
    connect(snapAct, &QAction::triggered, this, &MainWindow::takeScreenshot);

    // Settings
    auto *settingsMenu = mb->addMenu("Settings");
    auto *prefAct = settingsMenu->addAction("Preferences…");
    connect(prefAct, &QAction::triggered, this, &MainWindow::openSettings);
}

void MainWindow::buildDockPanel()
{
    m_dock = new QDockWidget("Screenshots", this);
    m_dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable);
    m_dock->setStyleSheet(
        "QDockWidget { color: #888; font-family: 'Courier New'; font-size: 11px; }"
        "QDockWidget::title { background: #111; padding: 6px; border-bottom: 1px solid #1e1e1e; }"
    );

    m_thumbList = new QListWidget(m_dock);
    m_thumbList->setViewMode(QListWidget::IconMode);
    m_thumbList->setIconSize(QSize(180, 100));
    m_thumbList->setSpacing(6);
    m_thumbList->setResizeMode(QListWidget::Adjust);
    m_thumbList->setStyleSheet(
        "QListWidget { background: #0d0d0d; border: none; }"
        "QListWidget::item { background: #141414; border: 1px solid #1e1e1e; border-radius: 4px; color: #666; font-size: 9px; }"
        "QListWidget::item:hover { border-color: #e8c547; }"
        "QListWidget::item:selected { border-color: #e8c547; background: #1a1a0a; }"
    );

    m_dock->setWidget(m_thumbList);
    addDockWidget(Qt::RightDockWidgetArea, m_dock);
    m_dock->setMinimumWidth(220);
}

void MainWindow::connectSignals()
{
    // Player → UI
    connect(m_player, &VideoPlayer::positionChanged, this, &MainWindow::onPositionChanged);
    connect(m_player, &VideoPlayer::durationChanged, this, &MainWindow::onDurationChanged);
    connect(m_player, &VideoPlayer::playbackStateChanged, this, &MainWindow::onPlaybackStateChanged);
    connect(m_player, &VideoPlayer::fileLoaded, this, &MainWindow::onFileLoaded);

    // Timeline → seek
    connect(m_timeline, &TimelineWidget::seekRequested, this, &MainWindow::onSeekRequested);

    // Controls → actions
    connect(m_controls, &VideoControls::playPauseClicked, m_player, &VideoPlayer::togglePlay);
    connect(m_controls, &VideoControls::prevFrameClicked, this, &MainWindow::stepPrevFrame);
    connect(m_controls, &VideoControls::nextFrameClicked, this, &MainWindow::stepNextFrame);
    connect(m_controls, &VideoControls::seekBack5Clicked, this, &MainWindow::seekBack5);
    connect(m_controls, &VideoControls::seekFwd5Clicked,  this, &MainWindow::seekFwd5);
    connect(m_controls, &VideoControls::muteClicked,      this, &MainWindow::toggleMute);
    connect(m_controls, &VideoControls::screenshotClicked,this, &MainWindow::takeScreenshot);
    connect(m_controls, &VideoControls::subsToggleClicked,this, &MainWindow::toggleSubs);
    connect(m_controls, &VideoControls::settingsClicked,  this, &MainWindow::openSettings);
    connect(m_controls, &VideoControls::volumeChanged,    this, &MainWindow::onVolumeChanged);
    connect(m_controls, &VideoControls::fpsChanged,       this, &MainWindow::onFpsChanged);
}

// ── Slots ─────────────────────────────────────────────────────────────────

void MainWindow::openVideoFile()
{
    QString path = QFileDialog::getOpenFileName(
        this, "Open Video", QDir::homePath(),
        "Video Files (*.mp4 *.mov *.mkv *.webm *.avi *.m4v *.ts *.flv *.wmv);;All Files (*)"
    );
    if (path.isEmpty()) return;

    m_currentFilePath  = path;
    m_currentVideoName = QFileInfo(path).completeBaseName();

    m_player->loadFile(path);
    m_extractor->open(path);
    m_dropHint->setVisible(false);

    setWindowTitle(QString("FrameVault — %1").arg(m_currentVideoName));
    statusBar()->showMessage(QString("Loaded: %1").arg(path));
}

void MainWindow::openSubtitleFile()
{
    QString path = QFileDialog::getOpenFileName(
        this, "Load Subtitles", QDir::homePath(),
        "Subtitle Files (*.srt *.vtt);;All Files (*)"
    );
    if (path.isEmpty()) return;

    m_subtitles = SubtitleParser::parseSRT(path);
    m_player->setSubtitles(m_subtitles);
    showToast(QString("✓ Subtitles loaded — %1 entries").arg(m_subtitles.size()));
    statusBar()->showMessage(QString("Subtitles: %1 entries from %2")
                             .arg(m_subtitles.size()).arg(QFileInfo(path).fileName()));
}

void MainWindow::onFileLoaded(const QString &path)
{
    Q_UNUSED(path)
    // Sync fps from extractor if available
    if (m_extractor->isOpen() && m_extractor->fps() > 0) {
        m_fps = m_extractor->fps();
        m_controls->setFps(m_fps);
    }
}

void MainWindow::onPositionChanged(double secs)
{
    m_timeline->setPosition(secs);
    m_controls->setPosition(secs);
    updateFrameLabel();
}

void MainWindow::onDurationChanged(double secs)
{
    m_timeline->setDuration(secs);
    m_controls->setDuration(secs);
}

void MainWindow::onPlaybackStateChanged(bool playing)
{
    m_controls->setPlaying(playing);
}

void MainWindow::onSeekRequested(double secs)
{
    m_player->seekTo(secs);
}

void MainWindow::onVolumeChanged(int val)
{
    m_player->setVolume(val);
}

void MainWindow::onFpsChanged(double fps)
{
    m_fps = fps;
    updateFrameLabel();
}

void MainWindow::stepPrevFrame()
{
    if (!m_extractor->isOpen()) return;
    m_player->pause();
    QImage frame = m_extractor->prevFrame();
    if (!frame.isNull()) {
        double t = m_extractor->currentTime();
        m_player->seekTo(t);
    }
}

void MainWindow::stepNextFrame()
{
    if (!m_extractor->isOpen()) return;
    m_player->pause();
    QImage frame = m_extractor->nextFrame();
    if (!frame.isNull()) {
        double t = m_extractor->currentTime();
        m_player->seekTo(t);
    }
}

void MainWindow::seekBack5()
{
    m_player->seekTo(m_player->position() - 5.0);
}

void MainWindow::seekFwd5()
{
    m_player->seekTo(m_player->position() + 5.0);
}

void MainWindow::takeScreenshot()
{
    if (m_currentFilePath.isEmpty()) {
        showToast("No video loaded.", true);
        return;
    }

    // Pause and extract the exact frame via FFmpeg
    m_player->pause();
    double t = m_player->position();

    QImage frame = m_extractor->isOpen()
                     ? m_extractor->frameAt(t)
                     : QImage();

    if (frame.isNull()) {
        showToast("Could not extract frame.", true);
        return;
    }

    // Get current subtitle for burn-in
    QString sub = m_subsVisible
                    ? SubtitleParser::subtitleAt(m_subtitles, t)
                    : QString();

    QString savedPath = m_ssManager->capture(frame, m_fx,
                                             m_currentVideoName, t, sub);
    if (savedPath.isEmpty()) {
        showToast("Failed to save screenshot.", true);
        return;
    }

    QString name = QFileInfo(savedPath).completeBaseName();
    showToast(QString("📸  Saved: %1.png").arg(name));
    addScreenshotThumb(savedPath, name, t);
    statusBar()->showMessage(QString("Screenshot saved → %1").arg(savedPath));
}

void MainWindow::toggleSubs()
{
    m_subsVisible = !m_subsVisible;
    m_player->setSubtitlesVisible(m_subsVisible);
    m_controls->setSubsActive(m_subsVisible);
    showToast(m_subsVisible ? "Subtitles ON" : "Subtitles OFF");
}

void MainWindow::toggleMute()
{
    bool nowMuted = !m_player->isMuted();
    m_player->setMuted(nowMuted);
    m_controls->setMuted(nowMuted);
}

void MainWindow::toggleFullscreen()
{
    if (isFullScreen())
        showNormal();
    else
        showFullScreen();
}

void MainWindow::openSettings()
{
    SettingsDialog dlg(m_hotkeys, &m_ssSettings, &m_fx, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_controls->setColorSpace(m_ssSettings.colorSpace);
        saveSettings();
        showToast("✓ Settings saved");
    }
}

// ── Helpers ───────────────────────────────────────────────────────────────

void MainWindow::updateFrameLabel()
{
    double pos = m_player->position();
    int frameNum = (int)(pos * m_fps);
    m_controls->setFrameNumber(frameNum);
}

void MainWindow::addScreenshotThumb(const QString &path,
                                    const QString &name,
                                    double         timeSecs)
{
    Q_UNUSED(timeSecs)
    QPixmap px(path);
    if (px.isNull()) return;

    auto *item = new QListWidgetItem(
        QIcon(px.scaled(180, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation)),
        name, m_thumbList
    );
    m_thumbList->insertItem(0, item);
    m_thumbList->scrollToTop();
}

void MainWindow::showToast(const QString &message, bool isError)
{
    m_toastLabel->setText(message);
    m_toastLabel->setStyleSheet(QString(
        "QLabel {"
        "  background: %1;"
        "  border: 1px solid %2;"
        "  color: %3;"
        "  border-radius: 6px;"
        "  padding: 6px 18px;"
        "  font-family: 'Courier New';"
        "  font-size: 12px;"
        "}"
    ).arg(isError ? "#2a0a0a" : "#0a1a0a",
          isError ? "#c04040" : "#40a060",
          isError ? "#f08080" : "#80e0a0"));

    // Centre the toast at the top of the window
    m_toastLabel->adjustSize();
    int tx = (width() - m_toastLabel->width()) / 2;
    m_toastLabel->move(tx, 40);
    m_toastLabel->setVisible(true);
    m_toastLabel->raise();

    m_toastTimer->start(2800);
}

void MainWindow::hideToast()
{
    m_toastLabel->setVisible(false);
}

// ── Drag & Drop ───────────────────────────────────────────────────────────

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const auto urls = event->mimeData()->urls();
    if (urls.isEmpty()) return;

    QString path = urls.first().toLocalFile();
    QFileInfo fi(path);
    QString ext = fi.suffix().toLower();

    if (ext == "srt" || ext == "vtt") {
        m_subtitles = SubtitleParser::parseSRT(path);
        m_player->setSubtitles(m_subtitles);
        showToast(QString("✓ Subtitles loaded — %1 entries").arg(m_subtitles.size()));
    } else {
        m_currentFilePath  = path;
        m_currentVideoName = fi.completeBaseName();
        m_player->loadFile(path);
        m_extractor->open(path);
        m_dropHint->setVisible(false);
        setWindowTitle(QString("FrameVault — %1").arg(m_currentVideoName));
        statusBar()->showMessage(QString("Loaded: %1").arg(path));
    }
}

// ── Keyboard ──────────────────────────────────────────────────────────────

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    QKeySequence seq(event->key());
    if (!m_hotkeys->hasAction(seq)) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    event->accept();
    switch (m_hotkeys->actionForKey(seq)) {
        case Action::PlayPause:    m_player->togglePlay();  break;
        case Action::PrevFrame:    stepPrevFrame();          break;
        case Action::NextFrame:    stepNextFrame();          break;
        case Action::Screenshot:   takeScreenshot();         break;
        case Action::ToggleSubs:   toggleSubs();             break;
        case Action::SeekBack5:    seekBack5();              break;
        case Action::SeekForward5: seekFwd5();               break;
        case Action::MuteToggle:   toggleMute();             break;
        case Action::Fullscreen:   toggleFullscreen();       break;
    }
}

// ── Persistence ───────────────────────────────────────────────────────────

void MainWindow::saveSettings()
{
    m_appSettings.setValue("geometry",             saveGeometry());
    m_appSettings.setValue("saveFolder",           m_ssSettings.saveFolder);
    m_appSettings.setValue("fileNameTemplate",     m_ssSettings.fileNameTemplate);
    m_appSettings.setValue("screenshotCounter",    m_ssSettings.counter);
    m_appSettings.setValue("colorSpace",           m_ssSettings.colorSpace);
    m_appSettings.setValue("fx/sharpness",         m_fx.sharpness);
    m_appSettings.setValue("fx/saturation",        m_fx.saturation);
    m_appSettings.setValue("fx/brightness",        m_fx.brightness);
    m_appSettings.setValue("fx/contrast",          m_fx.contrast);
    m_appSettings.setValue("fx/grain",             m_fx.grain);
    m_appSettings.setValue("volume",               m_controls ? 100 : 100);
    m_hotkeys->save(m_appSettings);
}

void MainWindow::loadSettings()
{
    m_ssSettings.saveFolder       = m_appSettings.value("saveFolder",
        QDir::homePath() + "/Pictures/FrameVault").toString();
    m_ssSettings.fileNameTemplate = m_appSettings.value("fileNameTemplate",
        "{video}_{timecode}_{counter}").toString();
    m_ssSettings.counter          = m_appSettings.value("screenshotCounter", 1).toInt();
    m_ssSettings.colorSpace       = m_appSettings.value("colorSpace", "Rec.709").toString();

    m_fx.sharpness  = m_appSettings.value("fx/sharpness",  0).toInt();
    m_fx.saturation = m_appSettings.value("fx/saturation", 100).toInt();
    m_fx.brightness = m_appSettings.value("fx/brightness", 100).toInt();
    m_fx.contrast   = m_appSettings.value("fx/contrast",   100).toInt();
    m_fx.grain      = m_appSettings.value("fx/grain",      0).toInt();

    m_hotkeys->load(m_appSettings);
    m_controls->setColorSpace(m_ssSettings.colorSpace);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    event->accept();
}

void MainWindow::resizeEvent(QResizeEvent *e)
{
    QMainWindow::resizeEvent(e);
    if (m_dropHint && m_player) {
        m_dropHint->setGeometry(0, 0, m_player->width(), m_player->height());
    }
}
