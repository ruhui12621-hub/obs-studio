#include "../../frontend/widgets/WindowsMonitoringDevice.hpp"

#include <cstdio>

static OBSMonitoring::Endpoints devices;
static int enumerations;

static void Enumerate(obs_enum_audio_device_cb callback, void *data)
{
	++enumerations;
	for (const auto &device : devices)
		callback(data, device.name.c_str(), device.id.c_str());
}

static bool Lookup(const char *id, const char *, char **resolved, char **stable)
{
	// An inactive endpoint still resolves, and an endpoint may disappear after enumeration.
	if (!strcmp(id, "missing") || !strcmp(id, "gone"))
		return false;

	*resolved = bstrdup(!strcmp(id, "stable") ? "primary" : id);
	*stable = bstrdup("current-stable");
	return true;
}

static bool Check(const char *id, const char *stable, const char *name, const char *expected)
{
	config_t *config = nullptr;
	if (config_open_string(&config, "[Audio]\n") != CONFIG_SUCCESS)
		return false;

	config_set_string(config, "Audio", "MonitoringDeviceId", id);
	config_set_string(config, "Audio", "MonitoringDeviceStableId", stable);
	config_set_string(config, "Audio", "MonitoringDeviceName", name);
	OBSMonitoring::Resolve(config, Enumerate, Lookup);

	const char *actual = config_get_string(config, "Audio", "MonitoringDeviceId");
	const char *actualStable = config_get_string(config, "Audio", "MonitoringDeviceStableId");
	bool ok = !strcmp(actual, expected) && !strcmp(actualStable, strcmp(id, expected) ? "current-stable" : stable);
	if (!ok)
		fprintf(stderr, "Expected %s, got %s (stable ID %s)\n", expected, actual, actualStable);
	config_close(config);
	return ok;
}

int main()
{
	devices = {{"Headset", "new"}, {"Other", "primary"}};
	if (!Check("default", "", "Headset", "default") || enumerations != 0)
		return 1;
	if (!Check("primary", "current-stable", "Headset", "primary") ||
	    !Check("inactive", "stable", "Headset", "primary") ||
	    !Check("missing", "", "Headset", "new") || !Check("inactive", "", "Headset", "new") ||
	    !Check("missing", "", "", "missing") || !Check("missing", "", "Head", "missing"))
		return 1;
	devices.push_back({"Headset", "duplicate"});
	if (!Check("missing", "", "Headset", "missing"))
		return 1;
	devices = {{"Unrelated", "only"}};
	if (!Check("missing", "", "Headset", "missing"))
		return 1;
	devices = {{"Headset", "gone"}};
	if (!Check("missing", "missing", "Headset", "missing"))
		return 1;
	devices.clear();
	return Check("missing", "stable", "Headset", "missing") ? 0 : 1;
}
