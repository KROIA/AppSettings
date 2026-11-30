#pragma once
#include "AppSettings.h"
#include "UnitTest.h"
#include <QJsonArray>
#include <QJsonObject>

/// <summary>
/// Checks that a Selection is saved by value and loaded against the app's current options and labels.
/// </summary>
class Test_selection : public UnitTest::Test
{
	TEST_CLASS(Test_selection)
public:
	Test_selection()
		: Test("Test_selection")
	{
		ADD_TEST(Test_selection::languageChange);
		ADD_TEST(Test_selection::oldFormat);
		ADD_TEST(Test_selection::staleListDoesNotOverride);
	}

private:
	class SelGroup : public AppSettings::SettingsGroup
	{
	public:
		using SettingsGroup::save;
		using SettingsGroup::load;
		SelGroup(const AppSettings::Selection& sel)
			: SettingsGroup("Sel")
			, m_sel("Mode", QVariant::fromValue(sel))
		{
			addSetting(m_sel);
		}
		AppSettings::Setting m_sel;
	};

	static AppSettings::Selection selectionOf(const SelGroup& g)
	{
		return g.m_sel.getValue().value<AppSettings::Selection>();
	}

	TEST_FUNCTION(languageChange)
	{
		TEST_START;
		SelGroup en(AppSettings::Selection({ "a", "b", "c" }, { "Apple", "Banana", "Cherry" }));
		AppSettings::Selection s = selectionOf(en);
		TEST_ASSERT(s.select("b"));
		en.m_sel.setValue(QVariant::fromValue(s));
		QJsonObject json;
		en.save(json);

		SelGroup de(AppSettings::Selection({ "a", "b", "c" }, { "Apfel", "Banane", "Kirsche" }));
		TEST_ASSERT(de.load(json));
		AppSettings::Selection loaded = selectionOf(de);
		TEST_ASSERT(loaded.getSelectedValue() == "b");
		TEST_ASSERT(loaded.getSelected() == "Banane");
		TEST_ASSERT(loaded.getSelection()[0] == "Apfel");
		TEST_ASSERT(!loaded.setLabels({ "x" }));
	}

	TEST_FUNCTION(oldFormat)
	{
		TEST_START;
		QJsonObject sel;
		sel["selection"] = QJsonArray::fromStringList({ "a", "b" });
		sel["selected"] = "b";
		QJsonObject json;
		json["Sel"] = QJsonObject{ {"Mode", sel} };
		SelGroup g(AppSettings::Selection({ "a", "b" }));
		TEST_ASSERT(g.load(json));
		TEST_ASSERT(selectionOf(g).getSelectedValue() == "b");
	}

	TEST_FUNCTION(staleListDoesNotOverride)
	{
		TEST_START;
		QJsonObject sel;
		sel["selection"] = QJsonArray::fromStringList({ "old1", "old2" });
		sel["selected"] = "old2";
		QJsonObject json;
		json["Sel"] = QJsonObject{ {"Mode", sel} };
		SelGroup g(AppSettings::Selection({ "a", "b" }, 1));
		g.load(json);
		AppSettings::Selection s = selectionOf(g);
		TEST_ASSERT(s.getValues() == QStringList({ "a", "b" }));
		TEST_ASSERT(s.getSelectedIndex() == 1);
	}
};
