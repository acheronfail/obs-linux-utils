#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QAction>
#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolBar>

OBS_DECLARE_MODULE()

namespace {

constexpr auto liveWindowStyle = R"(
QMainWindow#OBSBasic,
QMainWindow#OBSBasic QMenuBar,
QMainWindow#OBSBasic QStatusBar {
    background-color: #36171f;
    color: #fff4f5;
}
QMainWindow#OBSBasic QDockWidget {
    color: #fff4f5;
}
QMainWindow#OBSBasic QDockWidget::title {
    background-color: #60202e;
    border-color: #9e3e50;
}
#controlsFrame QPushButton[class~="state-active"]:enabled,
QDockWidget QPushButton:checked:enabled,
QDockWidget QToolButton:checked:enabled,
QDockWidget QListView::item:selected:enabled,
QDockWidget QTreeView::item:selected:enabled,
QDockWidget QTableView::item:selected:enabled,
SceneTree::item:checked,
QTabBar::tab:selected,
QComboBox::item:selected:enabled,
QComboBox QAbstractItemView::item:selected:enabled,
QMenuBar::item:selected:enabled,
QMenu::item:selected:enabled {
    background-color: #a51d36;
    border-color: #d45168;
    color: #fff4f5;
}
#controlsFrame QPushButton[class~="state-active"]:enabled:hover,
QDockWidget QPushButton:checked:enabled:hover,
QDockWidget QToolButton:checked:enabled:hover,
QDockWidget QListView::item:selected:enabled:hover,
QDockWidget QTreeView::item:selected:enabled:hover,
QDockWidget QTableView::item:selected:enabled:hover,
SceneTree::item:checked:hover {
    background-color: #b52a43;
}
#controlsFrame QPushButton[class~="state-active"]:enabled:pressed {
    background-color: #7f172b;
}
QDockWidget QListView::item:selected:focus,
QDockWidget QTreeView::item:selected:focus,
QDockWidget QTableView::item:selected:focus,
SceneTree::item:checked:focus {
    border-color: #fff4f5;
}
QDockWidget QAbstractItemView,
QDockWidget QLineEdit,
QComboBox,
QComboBox QAbstractItemView {
    selection-background-color: #a51d36;
    selection-color: #fff4f5;
}
QDockWidget QComboBox:focus,
QDockWidget QComboBox:on,
QDockWidget QAbstractSpinBox:focus,
QDockWidget QLineEdit:focus {
    border-color: #d45168;
}
QSlider::sub-page:horizontal:enabled,
QSlider::add-page:vertical:enabled {
    background-color: #a51d36;
}
/* The mixer marks non-active categories with a style class. */
VolumeControl[class=""] .mixer-category,
VolumeControl[class="VolumeControl"] .mixer-category {
    background-color: #60202e;
    color: #fff4f5;
}
VolumeControl[class="volume-pinned"] .mixer-category {
    background-color: #a51d36;
    color: #fff4f5;
}
)";

class LiveReminder final : public QObject {
public:
	explicit LiveReminder(QMainWindow *window, QAction *action)
		: QObject(window), window(window), action(action)
	{
		action->setCheckable(true);
		connect(action, &QAction::toggled, this, &LiveReminder::setVisible);

		timer.setInterval(250);
		connect(&timer, &QTimer::timeout, this, &LiveReminder::updateClock);
		obs_frontend_add_event_callback(frontendEvent, this);
	}

	void shutdown()
	{
		if (callbackRegistered) {
			obs_frontend_remove_event_callback(frontendEvent, this);
			callbackRegistered = false;
		}
		setVisible(false);
		delete action.data();
	}

private:
	static void frontendEvent(enum obs_frontend_event event, void *context)
	{
		auto &reminder = *static_cast<LiveReminder *>(context);
		switch (event) {
		case OBS_FRONTEND_EVENT_FINISHED_LOADING:
			reminder.setStreaming(obs_frontend_streaming_active());
			break;
		case OBS_FRONTEND_EVENT_STREAMING_STARTED:
			reminder.setStreaming(true);
			break;
		case OBS_FRONTEND_EVENT_STREAMING_STOPPED:
			reminder.setStreaming(false);
			break;
		case OBS_FRONTEND_EVENT_EXIT:
			reminder.shutdown();
			break;
		default:
			break;
		}
	}

	void setStreaming(bool active)
	{
		if (active == streaming)
			return;

		streaming = active;
		{
			const QSignalBlocker block(action);
			action->setChecked(false);
			action->setEnabled(!active);
		}

		if (active && toolbar) {
			// A real stream can start while the preview is already visible.
			previewLabel->hide();
			elapsed.start();
			updateClock();
		}
		setVisible(active);
	}

	void setVisible(bool enabled)
	{
		if (enabled == (toolbar != nullptr))
			return;

		if (enabled) {
			originalStyle = window->styleSheet();
			window->setStyleSheet(originalStyle + QString::fromLatin1(liveWindowStyle));
			createBanner();
			elapsed.start();
			updateClock();
			timer.start();
			return;
		}

		timer.stop();
		window->removeToolBar(toolbar);
		delete toolbar;
		toolbar = nullptr;
		clockLabel = nullptr;
		previewLabel = nullptr;
		window->setStyleSheet(originalStyle);
		originalStyle.clear();
	}

	void createBanner()
	{
		toolbar = new QToolBar(window);
		toolbar->setObjectName(QStringLiteral("liveReminderBanner"));
		toolbar->setMovable(false);
		toolbar->setFloatable(false);
		toolbar->setAllowedAreas(Qt::TopToolBarArea);
		toolbar->toggleViewAction()->setVisible(false);
		toolbar->setStyleSheet(QStringLiteral(R"(
QToolBar#liveReminderBanner {
    background: #a51d36;
    border: none;
    border-bottom: 2px solid #ed7086;
    margin: 0;
    padding: 0;
    spacing: 0;
}
)"));

		auto *content = new QWidget(toolbar);
		content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
		auto *layout = new QHBoxLayout(content);
		layout->setContentsMargins(14, 6, 14, 6);
		layout->setSpacing(12);

		auto *indicator = new QWidget(content);
		indicator->setObjectName(QStringLiteral("liveReminderIndicator"));
		indicator->setFixedSize(10, 10);
		indicator->setStyleSheet(QStringLiteral(
			"#liveReminderIndicator { background: #ffffff; border-radius: 5px; }"));
		layout->addWidget(indicator);

		auto *liveLabel = new QLabel(QStringLiteral("LIVE"), content);
		liveLabel->setStyleSheet(QStringLiteral("color: #ffffff; font-size: 17px; font-weight: 700;"));
		layout->addWidget(liveLabel);

		clockLabel = new QLabel(content);
		clockLabel->setStyleSheet(
			QStringLiteral("color: #ffffff; font-family: monospace; font-size: 15px; font-weight: 600;"));
		layout->addWidget(clockLabel);
		layout->addStretch();

		previewLabel = new QLabel(QStringLiteral("PREVIEW"), content);
		previewLabel->setStyleSheet(QStringLiteral(
			"color: #fff2f4; background: #78142a; border-radius: 4px; padding: 3px 8px;"
			"font-size: 11px; font-weight: 700;"));
		layout->addWidget(previewLabel);
		previewLabel->setVisible(!streaming);

		toolbar->addWidget(content);
		window->addToolBar(Qt::TopToolBarArea, toolbar);
		toolbar->show();
	}

	void updateClock()
	{
		const auto seconds = elapsed.elapsed() / 1000;
		clockLabel->setText(QStringLiteral("%1:%2:%3")
					    .arg(seconds / 3600, 2, 10, QLatin1Char('0'))
					    .arg(seconds / 60 % 60, 2, 10, QLatin1Char('0'))
					    .arg(seconds % 60, 2, 10, QLatin1Char('0')));
	}

	QMainWindow *window;
	QPointer<QAction> action;
	QToolBar *toolbar = nullptr;
	QLabel *clockLabel = nullptr;
	QLabel *previewLabel = nullptr;
	QTimer timer;
	QElapsedTimer elapsed;
	QString originalStyle;
	bool streaming = false;
	bool callbackRegistered = true;
};

QPointer<LiveReminder> reminder;

} // namespace

bool obs_module_load()
{
	auto *window = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	if (!window)
		return false;

	auto *action = static_cast<QAction *>(obs_frontend_add_tools_menu_qaction("Live Reminder Preview"));
	if (!action)
		return false;

	reminder = new LiveReminder(window, action);
	return true;
}

const char *obs_module_name()
{
	return "Live Reminder";
}

const char *obs_module_description()
{
	return "Shows a red live indicator while OBS is streaming.";
}

void obs_module_unload()
{
	if (reminder) {
		reminder->shutdown();
		delete reminder.data();
	}
}
