#pragma once

#include "model.hpp"
#include "provider/provider.hpp"

namespace OpenPanel{

	class Analytics {
		std::unique_ptr<Provider> m_Provider;

		// OpenPanel derives device/session server-side. Identity (profileId) and
		// groups are passed per event rather than held as global state, so events
		// about different users can be emitted concurrently without races.
		std::string m_UserAgent;
		std::vector<Property> m_GlobalProperties;

		Provider::LogFunctionType m_LogFunction = Provider::DefaultLogFunction;
	public:
		Analytics(std::unique_ptr<Provider> &&provider);

		Analytics(std::unique_ptr<HttpClient> &&client, const std::string &client_id, const std::string &client_secret, const std::string &api_url = "https://api.openpanel.dev");

		// Track an event. Global properties are merged in; explicit attributes win.
		// profile_id attributes the event to a user; groups attach it to e.g. a chat.
		void Track(const std::string &event_name, const std::vector<Property> &properties = {}, const std::string &profile_id = {}, const std::vector<std::string> &groups = {});

		// Associate a profile with an identity. profile_id is required by the API.
		void Identify(const std::string &profile_id, const Identity &identity = {});

		// Convenience: just the display name (maps to native firstName/lastName).
		void Identify(const std::string &profile_id, const std::string &first_name, const std::string &last_name);

		// Convenience: only custom traits, no native name fields.
		void Identify(const std::string &profile_id, const std::vector<Property> &traits);

		void Increment(const std::string &profile_id, const std::string &property, double value = 1.0);

		void Decrement(const std::string &profile_id, const std::string &property, double value = 1.0);

		// Create or update a group (e.g. a chat) and its traits. group_type is the
		// group's namespace; group_id its stable identifier.
		void UpsertGroup(const std::string &group_type, const std::string &group_id, const std::string &name = {}, const std::vector<Property> &traits = {});

		// Link a profile to one or more groups. Groups are not auto-attached to
		// events; pass them on Track too where you want group dimensions.
		void AssignGroup(const std::string &profile_id, const std::vector<std::string> &group_ids);

		void RecordEvent(Event &&event);

		void Flush();

		void SetGlobalProperty(const std::string &key, std::variant<std::string, float, double, bool> value);

		// Without this, a string literal binds to the bool arm of the variant.
		void SetGlobalProperty(const std::string &key, const char *value) { SetGlobalProperty(key, std::string(value)); }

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
