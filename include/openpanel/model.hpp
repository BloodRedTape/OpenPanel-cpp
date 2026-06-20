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
		Decrement,
		Group,
		AssignGroup
	};

	extern const char *ToString(EventType type);

	struct Property {
		std::string Key;
		std::variant<std::string, float, double, bool> Value;

		Property() = default;
		Property(std::string key, std::variant<std::string, float, double, bool> value): Key(std::move(key)), Value(std::move(value)) {}
		// Without this, a string literal value binds to the bool arm of the variant.
		Property(std::string key, const char *value): Key(std::move(key)), Value(std::string(value)) {}
	};

	// Profile traits for Identify. FirstName/LastName/Email/Avatar map to
	// OpenPanel's native top-level profile fields (shown on the profile card);
	// Properties carries any extra custom traits.
	struct Identity {
		std::optional<std::string> FirstName;
		std::optional<std::string> LastName;
		std::optional<std::string> Email;
		std::optional<std::string> Avatar;
		std::vector<Property> Properties;
	};

	// One {type, payload} message; which payload fields apply depends on Type.
	struct Event {
		EventType Type = EventType::Track;

		// Track
		std::string Name;
		std::string TimeStamp;
		std::vector<Property> Properties;
		std::vector<std::string> Groups;

		// Track / Identify / Increment / Decrement / AssignGroup
		std::string ProfileId;

		// Group: identifies/updates a group and its traits. GroupId is also used
		// as the group's "type" (its namespace, e.g. "chat"). AssignGroup links a
		// profile to GroupIds.
		std::string GroupType;
		std::string GroupId;
		std::string GroupName;
		std::vector<std::string> GroupIds;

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
