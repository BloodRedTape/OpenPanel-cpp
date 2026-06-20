#pragma once

#include <string>
#include <vector>
#include <variant>
#include <optional>

namespace OpenPanel{

	enum class EventType {
		Track,
		Identify,
		Increment,
		Decrement
	};

	extern const char *ToString(EventType type);

	struct Property {
		std::string Key;
		std::variant<std::string, float, double, bool> Value;
	};

	// One {type, payload} message; which payload fields apply depends on Type.
	struct Event {
		EventType Type = EventType::Track;

		// Track
		std::string Name;
		std::string TimeStamp;
		std::vector<Property> Properties;
		std::vector<std::string> Groups;

		// Track / Identify / Increment / Decrement
		std::string ProfileId;

		// Identify
		std::optional<std::string> FirstName;
		std::optional<std::string> LastName;
		std::optional<std::string> Email;
		std::optional<std::string> Avatar;

		// Increment / Decrement
		std::string IncProperty;
		double IncValue = 1.0;

		// Sent as the User-Agent header; OpenPanel derives device/os/browser from it.
		std::string UserAgent;

		std::string ToJson()const;
	};

}//namespace OpenPanel::
