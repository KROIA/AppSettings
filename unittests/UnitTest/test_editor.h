#pragma once
#include "AppSettings.h"
#include "UnitTest.h"
#include <QApplication>
#include <QPushButton>
#include <QTemporaryDir>
#include <QFile>
#include <QTreeWidget>

/// <summary>
/// Checks the group selection, the saved()/cancelled() signals and the selective save of UI_AppSettingsEditor.
/// </summary>
class Test_editor : public UnitTest::Test
{
	TEST_CLASS(Test_editor)
public:
	Test_editor()
		: Test("Test_editor")
	{
		ADD_TEST(Test_editor::chosenGroups);
		ADD_TEST(Test_editor::cancelSignals);
	}

private:
	class Group : public AppSettings::SettingsGroup
	{
	public:
		Group(const QString& name)
			: SettingsGroup(name)
			, m_value("Value", 1)
		{
			addSetting(m_value);
		}
		AppSettings::Setting m_value;
	};

	class Owner : public AppSettings::ApplicationSettings
	{
	public:
		Owner(const QString& path, const QString& name)
			: ApplicationSettings(path, name)
			, m_group(name + "Group")
		{
			addGroup(m_group);
		}
		Group m_group;
	};

	static QApplication& app()
	{
		static int argc = 1;
		static char appName[] = "UnitTest";
		static char* argv[] = { appName, nullptr };
		static QApplication application(argc, argv);
		return application;
	}

	static void click(AppSettings::UI::UI_AppSettingsEditor& editor, const char* name)
	{
		QPushButton* button = editor.findChild<QPushButton*>(name);
		if (button)
			button->click();
	}

	TEST_FUNCTION(chosenGroups)
	{
		TEST_START;
		app();

		QTemporaryDir dir;
		TEST_ASSERT(dir.isValid());
		Owner a(dir.path(), "A");
		Owner b(dir.path(), "B");
		// An invalid group which is not shown must not block saving
		b.m_group.setValidator([](const AppSettings::SettingsGroup&) { return QString("B is invalid"); });

		AppSettings::UI::UI_AppSettingsEditor editor;
		int saved = 0;
		int cancelled = 0;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::saved, [&saved] { ++saved; });
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::cancelled, [&cancelled] { ++cancelled; });

		editor.setGroups({ &a.m_group });
		editor.show();
		QTreeWidget* tree = editor.findChild<QTreeWidget*>();
		TEST_ASSERT(tree && tree->topLevelItemCount() == 1);

		// Changing the groups of a visible editor rebuilds the tree
		editor.setGroups({ &a.m_group, &b.m_group });
		TEST_ASSERT(tree->topLevelItemCount() == 2);
		editor.setGroups({ &a.m_group });
		TEST_ASSERT(tree->topLevelItemCount() == 1);

		TEST_ASSERT(AppSettings::UI::UI_AppSettingsEditor::getOwners({ &a.m_group }) == std::vector<AppSettings::ApplicationSettings*>{ &a });

		click(editor, "save_pushButton");
		TEST_ASSERT(saved == 1 && cancelled == 0);
		TEST_ASSERT(!editor.isVisible());
		TEST_ASSERT(QFile::exists(a.getFilePath()));
		TEST_ASSERT(!QFile::exists(b.getFilePath()));
	}

	TEST_FUNCTION(cancelSignals)
	{
		TEST_START;
		app();

		QTemporaryDir dir;
		Owner a(dir.path(), "A");
		AppSettings::UI::UI_AppSettingsEditor editor;
		int saved = 0;
		int cancelled = 0;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::saved, [&saved] { ++saved; });
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::cancelled, [&cancelled] { ++cancelled; });
		editor.setGroups({ &a.m_group });

		editor.show();
		click(editor, "cancel_pushButton");
		TEST_ASSERT(cancelled == 1 && saved == 0);

		// The window's own close button
		editor.show();
		editor.close();
		TEST_ASSERT(cancelled == 2 && saved == 0);
		TEST_ASSERT(!QFile::exists(a.getFilePath()));
	}
};
