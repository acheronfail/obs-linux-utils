#include <obs-frontend-api.h>
#include <obs-module.h>
#include <obs.hpp>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

#include <cstring>
#include <memory>

OBS_DECLARE_MODULE()

namespace {

constexpr int retryDelayMs = 1000;
constexpr int requestTimeoutMs = 5000;

QUrl browserUrl(obs_source_t *source)
{
	if (!source || obs_source_removed(source))
		return {};

	OBSDataAutoRelease settings = obs_source_get_settings(source);
	if (obs_data_get_bool(settings, "is_local_file"))
		return {};

	const QUrl url(QString::fromUtf8(obs_data_get_string(settings, "url")));
	if (!url.isValid() || url.host().isEmpty() || (url.scheme() != "http" && url.scheme() != "https"))
		return {};

	return url;
}

void refreshBrowser(obs_source_t *source)
{
	const std::unique_ptr<obs_properties_t, decltype(&obs_properties_destroy)> properties(
		obs_source_properties(source), obs_properties_destroy);
	auto *button = obs_properties_get(properties.get(), "refreshnocache");
	if (button) {
		obs_property_button_clicked(button, source);
		blog(LOG_INFO, "[browser-source-retry] Requested refresh for '%s'", obs_source_get_name(source));
	}
}

class BrowserChecks final : public QObject {
public:
	BrowserChecks()
	{
		obs_enum_sources(
			[](void *context, obs_source_t *source) {
				const auto *id = obs_source_get_unversioned_id(source);
				if (id && std::strcmp(id, "browser_source") == 0)
					static_cast<BrowserChecks *>(context)->check(OBSGetWeakRef(source));
				return true;
			},
			this);
	}

private:
	void check(const OBSWeakSource &weak)
	{
		const auto source = OBSGetStrongRef(weak);
		const auto url = browserUrl(source);
		if (url.isEmpty())
			return;

		// Use GET because some overlay servers do not implement HEAD.
		QNetworkRequest request(url);
		request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
		request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
		request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
		request.setRawHeader("Cache-Control", "no-cache");

		auto *reply = network->get(request);
		reply->setReadBufferSize(16 * 1024);
		connect(reply, &QNetworkReply::readyRead, reply, [reply] { reply->skip(reply->bytesAvailable()); });
		QTimer::singleShot(requestTimeoutMs, reply, &QNetworkReply::abort);
		connect(reply, &QNetworkReply::finished, this, [this, weak, url, reply] {
			reply->deleteLater();

			const auto source = OBSGetStrongRef(weak);
			const auto currentUrl = browserUrl(source);
			if (currentUrl.isEmpty())
				return;

			const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
			if (currentUrl == url && reply->error() == QNetworkReply::NoError && status >= 200 &&
			    status < 300 && status != 204 && status != 205) {
				refreshBrowser(source);
				return;
			}

			QTimer::singleShot(retryDelayMs, this, [this, weak] { check(weak); });
		});
	}

	QNetworkAccessManager *const network = new QNetworkAccessManager(this);
};

std::unique_ptr<BrowserChecks> checks;

void frontendEvent(enum obs_frontend_event event, void *)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_STREAMING_STARTED:
	case OBS_FRONTEND_EVENT_RECORDING_STARTED:
	case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STARTED:
		if (!checks)
			checks = std::make_unique<BrowserChecks>();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STOPPED:
	case OBS_FRONTEND_EVENT_RECORDING_STOPPED:
	case OBS_FRONTEND_EVENT_REPLAY_BUFFER_STOPPED:
		if (!obs_frontend_streaming_active() && !obs_frontend_recording_active() &&
		    !obs_frontend_replay_buffer_active())
			checks.reset();
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP:
	case OBS_FRONTEND_EVENT_EXIT:
		checks.reset();
		break;
	default:
		break;
	}
}

} // namespace

bool obs_module_load()
{
	obs_frontend_add_event_callback(frontendEvent, nullptr);
	return true;
}

const char *obs_module_name()
{
	return "Browser Source Retry";
}

const char *obs_module_description()
{
	return "Refreshes Browser Sources when their web servers are ready after streaming, recording, or replay buffer starts.";
}

void obs_module_unload()
{
	obs_frontend_remove_event_callback(frontendEvent, nullptr);
	checks.reset();
}
