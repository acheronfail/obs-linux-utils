#include <obs-frontend-api.h>
#include <obs-module.h>

#include <QAction>
#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPointer>
#include <QSignalBlocker>
#include <QSystemTrayIcon>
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
		tray.hide();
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
		case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPED:
			reminder.remindIfLive(QStringLiteral("Replay buffer stopped. You're still live."));
			break;
		case OBS_FRONTEND_EVENT_RECORDING_STOPPED:
			reminder.remindIfLive(QStringLiteral("Recording stopped. You're still live."));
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

		setVisible(active);
		if (active) {
			// A real stream can start while the preview is already visible.
			bannerMessage->hide();
			elapsed.restart();
			updateClock();

			QPixmap icon(24, 24);
			icon.fill(Qt::transparent);
			QPainter painter(&icon);
			painter.setRenderHint(QPainter::Antialiasing);
			painter.setPen(Qt::NoPen);
			painter.setBrush(QColor(QStringLiteral("#d42b4b")));
			painter.drawEllipse(3, 3, 18, 18);
			painter.end();
			tray.setIcon(QIcon(icon));
			tray.setToolTip(QStringLiteral("OBS is streaming"));
			tray.show();
		} else {
			tray.hide();
		}
	}

	void remindIfLive(const QString &message)
	{
		if (!streaming || !obs_frontend_streaming_active())
			return;

		bannerMessage->setText(message);
		bannerMessage->show();
		if (QSystemTrayIcon::isSystemTrayAvailable() && QSystemTrayIcon::supportsMessages()) {
			tray.showMessage(QStringLiteral("OBS is still live"), message, QSystemTrayIcon::Warning);
		}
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
		bannerMessage = nullptr;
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

		bannerMessage = new QLabel(QStringLiteral("PREVIEW"), content);
		bannerMessage->setStyleSheet(QStringLiteral(
			"color: #fff2f4; background: #78142a; border-radius: 4px; padding: 3px 8px;"
			"font-size: 11px; font-weight: 700;"));
		layout->addWidget(bannerMessage);
		bannerMessage->setVisible(!streaming);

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
	QLabel *bannerMessage = nullptr;
	QTimer timer;
	QElapsedTimer elapsed;
	QSystemTrayIcon tray;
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
