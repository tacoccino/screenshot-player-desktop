#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QSettings>
#include <QDockWidget>
#include <QListWidget>

#include "VideoPlayer.h"
#include "VideoControls.h"
#include "TimelineWidget.h"
#include "FrameExtractor.h"
#include "ScreenshotManager.h"
#include "PostProcessor.h"
#include "SubtitleParser.h"
#include "HotkeyManager.h"
#include "SettingsDialog.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void openVideoFile();
    void openSubtitleFile();
    void onPositionChanged(double secs);
    void onDurationChanged(double secs);
    void onPlaybackStateChanged(bool playing);
    void onSeekRequested(double secs);
    void onVolumeChanged(int val);
    void onFpsChanged(double fps);
    void stepPrevFrame();
    void stepNextFrame();
    void seekBack5();
    void seekFwd5();
    void takeScreenshot();
    void toggleSubs();
    void toggleMute();
    void toggleFullscreen();
    void openSettings();
    void onFileLoaded(const QString &path);
    void showToast(const QString &message, bool isError = false);
    void hideToast();

private:
    void buildUI();
    void buildMenuBar();
    void buildDockPanel();
    void connectSignals();
    void saveSettings();
    void loadSettings();
    void addScreenshotThumb(const QString &path, const QString &name, double timeSecs);
    void updateFrameLabel();

    // ── Core systems ──────────────────────────────────────────────────────
    VideoPlayer       *m_player;
    VideoControls     *m_controls;
    TimelineWidget    *m_timeline;
    FrameExtractor    *m_extractor;
    HotkeyManager     *m_hotkeys;
    ScreenshotSettings m_ssSettings;
    ScreenshotManager *m_ssManager;
    PostFX             m_fx;

    QVector<SubtitleEntry> m_subtitles;

    // ── State ─────────────────────────────────────────────────────────────
    QString m_currentFilePath;
    QString m_currentVideoName;
    double  m_fps         = 24.0;
    bool    m_subsVisible = true;

    // ── UI ────────────────────────────────────────────────────────────────
    QWidget      *m_centralWidget;
    QLabel       *m_toastLabel;
    QTimer       *m_toastTimer;
    QDockWidget  *m_dock;
    QListWidget  *m_thumbList;
    QLabel       *m_dropHint;

    QSettings    m_appSettings;
};
