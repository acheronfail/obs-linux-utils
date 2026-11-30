#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QAction>
#include <QMainWindow>
#include <QPointer>
#include <QSignalBlocker>

#include <optional>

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
#controlsFrame #broadcastButton[broadcastState="active"]:disabled {
    background-color: #60202e;
    border-color: #9e3e50;
    color: #e0acb6;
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
		connect(action, &QAction::toggled, this, &LiveReminder::setThemeActive);
		obs_frontend_add_event_callback(frontendEvent, this);
	}

	void shutdown()
	{
		if (callbackRegistered) {
			obs_frontend_remove_event_callback(frontendEvent, this);
			callbackRegistered = false;
		}
		setThemeActive(false);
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

		setThemeActive(active);
	}

	void setThemeActive(bool enabled)
	{
		if (enabled == originalStyle.has_value())
			return;

		if (enabled) {
			originalStyle = window->styleSheet();
			window->setStyleSheet(*originalStyle + QString::fromLatin1(liveWindowStyle));
			return;
		}

		window->setStyleSheet(*originalStyle);
		originalStyle.reset();
	}

	QMainWindow *window;
	QPointer<QAction> action;
	std::optional<QString> originalStyle;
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
	return "Applies a red accent while OBS is streaming.";
}

void obs_module_unload()
{
	if (reminder) {
		reminder->shutdown();
		delete reminder.data();
	}
}
