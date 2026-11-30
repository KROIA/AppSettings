#pragma once
#include "AppSettings.h"
#include "UnitTest.h"
#include <QFile>

/// <summary>
/// Checks the stable key of settings and groups: renaming (translation) must not break loading.
/// </summary>
class Test_key : public UnitTest::Test
{
	TEST_CLASS(Test_key)
public:
	Test_key()
		: Test("Test_key")
	{
		ADD_TEST(Test_key::renameKeepsValues);
		ADD_TEST(Test_key::noKeyFormatUnchanged);
	}

private:
	class Inner : public AppSettings::SettingsGroup
	{
	public:
		Inner()
			: SettingsGroup("Inner")
		{
			m_value.setKey("value");
			setKey("inner");
			addSetting(m_value);
		}
		AppSettings::Setting m_value = AppSettings::Setting("Value", 1);
	};
	class Outer : public AppSettings::SettingsGroup
	{
	public:
		Outer()
			: SettingsGroup("Outer")
		{
			setKey("outer");
			m_setting.setKey("setting");
			m_list.setKey("list");
			m_map.setKey("map");
			addSetting(m_setting);
			addSetting(m_list);
			addSetting(m_map);
			addGroup(m_inner);
		}
		AppSettings::Setting m_setting = AppSettings::Setting("Setting", 1);
		AppSettings::ListSetting m_list = AppSettings::ListSetting("List", { 1, 2 });
		AppSettings::MapSetting m_map = AppSettings::MapSetting("Map", { {"A", 1} });
		Inner m_inner;
	};
	class KeySettings : public AppSettings::ApplicationSettings
	{
	public:
		KeySettings(const QString& name)
			: ApplicationSettings(name)
		{
			setPath("settings");
			addGroup(m_outer);
		}
		Outer m_outer;
	};

	TEST_FUNCTION(renameKeepsValues)
	{
		TEST_START;
		KeySettings a("Test_key_rename");
		a.m_outer.m_setting.setValue(42);
		a.m_outer.m_list.setData({ 7, 8, 9 });
		a.m_outer.m_map.setMap({ {"A", 5}, {"B", 6} });
		a.m_outer.m_inner.m_value.setValue(99);
		TEST_ASSERT(a.save());

		KeySettings b("Test_key_rename");
		b.m_outer.setName("Aussen");
		b.m_outer.m_setting.setName("Einstellung");
		b.m_outer.m_list.setName("Liste");
		b.m_outer.m_map.setName("Karte");
		b.m_outer.m_inner.setName("Innen");
		b.m_outer.m_inner.m_value.setName("Wert");
		TEST_ASSERT(b.load());
		TEST_ASSERT(b.m_outer.m_setting.getValue() == 42);
		TEST_ASSERT(b.m_outer.m_list.getData().size() == 3);
		TEST_ASSERT(b.m_outer.m_list.getData()[2] == 9);
		TEST_ASSERT(b.m_outer.m_map.getMap().size() == 2);
		TEST_ASSERT(b.m_outer.m_inner.m_value.getValue() == 99);

		// lookup by key and by name
		TEST_ASSERT(b.getGroup("outer") != nullptr);
		TEST_ASSERT(b.getGroup("Aussen") != nullptr);
		TEST_ASSERT(b.m_outer.getSetting("setting") != nullptr);
		TEST_ASSERT(b.m_outer.getSetting("Einstellung") != nullptr);
	}

	TEST_FUNCTION(noKeyFormatUnchanged)
	{
		TEST_START;
		class G : public AppSettings::SettingsGroup
		{
		public:
			using SettingsGroup::save;
			G() : SettingsGroup("G") { addSetting(m_s); addSetting(m_l); }
			AppSettings::Setting m_s = AppSettings::Setting("S", 3);
			AppSettings::ListSetting m_l = AppSettings::ListSetting("L", { 1 });
		};
		G g;
		QJsonObject withoutKey;
		g.save(withoutKey);
		TEST_ASSERT(withoutKey.contains("G"));
		QJsonObject inner = withoutKey["G"].toObject();
		TEST_ASSERT(inner.contains("S"));
		TEST_ASSERT(inner.contains("L"));
		TEST_ASSERT(inner.size() == 2);
		TEST_ASSERT(g.getKey() == "G");
		TEST_ASSERT(g.m_s.getKey() == "S");
	}
};
