#pragma once

#include "model.hpp"
#include "provider/provider.hpp"

namespace OpenPanel{

	class Analytics {
		std::unique_ptr<Provider> m_Provider;

		// OpenPanel derives device/session server-side; the SDK only carries the
		// optional profile identity and a set of global properties attached to
		// every track event.
		std::string m_ProfileId;
		std::string m_UserAgent;
		std::vector<Property> m_GlobalProperties;

		Provider::LogFunctionType m_LogFunction = Provider::DefaultLogFunction;
	public:
		Analytics(std::unique_ptr<Provider> &&provider);

		Analytics(std::unique_ptr<HttpClient> &&client, const std::string &client_id, const std::string &client_secret, const std::string &api_url = "https://api.openpanel.dev");

		// Track an event. Global properties are merged in; explicit attributes win.
		void Track(const std::string &event_name, const std::vector<Property> &properties = {});

		// Associate the current profile with traits. profileId is required by the
		// API; pass empty to reuse the one set via SetProfileId.
		void Identify(const std::string &profile_id = {}, const std::vector<Property> &traits = {});

		void Increment(const std::string &property, double value = 1.0);

		void Decrement(const std::string &property, double value = 1.0);

		void RecordEvent(Event &&event);

		void Flush();

		// Persisted across events. Empty string clears it (anonymous).
		void SetProfileId(std::string profile_id);

		const std::string &GetProfileId()const;

		void SetGlobalProperty(const std::string &key, std::variant<std::string, float, double, bool> value);

		void ClearGlobalProperties();

		// Attached to every event as the User-Agent header; OpenPanel derives
		// device/os/browser from it server-side.
		void SetUserAgent(std::string user_agent);

		void SetLog(Provider::LogFunctionType &&log);

		std::string GetCurrentTimestamp() const;

	private:
		void Log(Verbosity verbosity, const std::string &message);
	};

}//namespace OpenPanel::
