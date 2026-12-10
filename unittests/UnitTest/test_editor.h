#pragma once
#include "AppSettings.h"
#include "UnitTest.h"
#include <QApplication>
#include <QPushButton>
#include <QTemporaryDir>
#include <QFile>
#include <QTreeWidget>
#include <QLineEdit>
#include <QToolButton>
#include <QColor>
#include "ui/DynamicInputWidget.h"
#include "ui/SettingsWidget.h"
#include <QLabel>
#include <QScrollArea>
#include <QKeySequence>
#include <QSpinBox>
#include <QPointer>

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
		ADD_TEST(Test_editor::warnings);
		ADD_TEST(Test_editor::colourInput);
		ADD_TEST(Test_editor::alignedRows);
		ADD_TEST(Test_editor::description);
		ADD_TEST(Test_editor::sections);
		ADD_TEST(Test_editor::groupPages);
		ADD_TEST(Test_editor::sectionAmpersand);
		ADD_TEST(Test_editor::placeholder);
		ADD_TEST(Test_editor::sectionExpanded);
		ADD_TEST(Test_editor::filterTree);
		ADD_TEST(Test_editor::rowHooks);
		ADD_TEST(Test_editor::currentGroup);
		ADD_TEST(Test_editor::filterSignal);
		ADD_TEST(Test_editor::inputRebuilt);
		ADD_TEST(Test_editor::languageChange);
	}

private:
	class Group : public AppSettings::SettingsGroup
	{
	public:
		using SettingsGroup::addGroup;
		Group(const QString& name)
			: SettingsGroup(name)
			, m_value("Value", 1)
		{
			addSetting(m_value);
		}
		AppSettings::Setting m_value;
	};

	class KeyGroup : public AppSettings::SettingsGroup
	{
	public:
		KeyGroup()
			: SettingsGroup("Keys")
			, m_short("A", QKeySequence("Ctrl+A"))
			, m_long("A much longer label for this shortcut", QKeySequence("Ctrl+B"))
		{
			addSetting(m_short);
			addSetting(m_long);
		}
		AppSettings::Setting m_short;
		AppSettings::Setting m_long;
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

	class TestEditor : public AppSettings::UI::UI_AppSettingsEditor
	{
	public:
		QStringList m_errors;
		QStringList m_warnings;
	protected:
		void showMessage(const QString& message, bool isError) override
		{
			(isError ? m_errors : m_warnings) << message;
		}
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

	TEST_FUNCTION(warnings)
	{
		TEST_START;
		app();

		QTemporaryDir dir;
		Owner a(dir.path(), "A");
		Group child("Child");
		a.m_group.addGroup(child);
		TEST_ASSERT(a.m_group.validateWarnings().isEmpty());
		a.m_group.setWarningValidator([](const AppSettings::SettingsGroup&) { return QString("w1"); });
		child.setWarningValidator([](const AppSettings::SettingsGroup&) { return QString("w2"); });
		TEST_ASSERT(a.m_group.validateWarnings() == "w1\nw2");
		TEST_ASSERT(a.m_group.validate().isEmpty());

		TestEditor editor;
		int saved = 0;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::saved, [&saved] { ++saved; });
		editor.setGroups({ &a.m_group });
		editor.show();
		QPushButton* save = editor.findChild<QPushButton*>("save_pushButton");
		TEST_ASSERT(save);
		save->click();
		TEST_ASSERT(saved == 1 && editor.m_errors.isEmpty());
		TEST_ASSERT(editor.m_warnings == QStringList{ "w1\nw2" });
		TEST_ASSERT(QFile::exists(a.getFilePath()));
		QFile::remove(a.getFilePath());

		// An error still blocks
		a.m_group.setValidator([](const AppSettings::SettingsGroup&) { return QString("bad"); });
		editor.show();
		save->click();
		TEST_ASSERT(saved == 1 && editor.m_errors == QStringList{ "bad" });
		TEST_ASSERT(editor.isVisible());
		TEST_ASSERT(!QFile::exists(a.getFilePath()));
	}

	TEST_FUNCTION(colourInput)
	{
		TEST_START;
		app();

		AppSettings::UI::DynamicInputWidget input;
		input.setValue(QColor("#1a73e8"));
		QLineEdit* text = input.findChild<QLineEdit*>("colour_lineEdit");
		TEST_ASSERT(text != nullptr);
		TEST_ASSERT(input.findChild<QToolButton*>("colour_button") != nullptr);
		QToolButton* clear = input.findChild<QToolButton*>("colour_clearButton");
		TEST_ASSERT(clear != nullptr);
		if (!text || !clear)
			return;
		TEST_ASSERT(text->text() == "#1a73e8");
		TEST_ASSERT(input.getValue().value<QColor>() == QColor("#1a73e8"));

		int changes = 0;
		QObject::connect(&input, &AppSettings::UI::DynamicInputWidget::valueChanged, [&changes] { ++changes; });
		text->setText("#00aa55");
		TEST_ASSERT(changes == 1);
		TEST_ASSERT(input.getValue().userType() == QMetaType::QColor);
		TEST_ASSERT(input.getValue().value<QColor>() == QColor("#00aa55"));

		clear->click();
		TEST_ASSERT(!input.getValue().value<QColor>().isValid());

		// The app may rename the field: getValue() does not look it up by name
		text->setText("#123456");
		text->setObjectName("renamed");
		TEST_ASSERT(input.getValue().userType() == QMetaType::QColor);
		TEST_ASSERT(input.getValue().value<QColor>() == QColor("#123456"));

		// Alpha disabled: a typed "#aarrggbb" is read as opaque
		input.setColourAlpha(false);
		input.setValue(QColor("#1a73e8"));
		QLineEdit* opaqueText = input.findChild<QLineEdit*>("colour_lineEdit");
		TEST_ASSERT(opaqueText);
		if (!opaqueText)
			return;
		opaqueText->setText("#80ff0000");
		TEST_ASSERT(input.getValue().value<QColor>() == QColor(255, 0, 0));
	}

	TEST_FUNCTION(placeholder)
	{
		TEST_START;
		app();

		AppSettings::Setting colour("Colour", QColor());
		AppSettings::Setting text("Text", QString());
		AppSettings::UI::SettingsWidget colourRow;
		colourRow.setSetting(&colour);
		QLineEdit* colourEdit = colourRow.findChild<QLineEdit*>("colour_lineEdit");
		TEST_ASSERT(colourEdit && !colourEdit->placeholderText().isEmpty()); // library default

		colour.setPlaceholder("none");
		text.setPlaceholder("empty");
		TEST_ASSERT(colour.getPlaceholder() == "none");
		colourRow.setSetting(&colour);
		colourEdit = colourRow.findChild<QLineEdit*>("colour_lineEdit");
		TEST_ASSERT(colourEdit && colourEdit->placeholderText() == "none");

		AppSettings::UI::SettingsWidget textRow;
		textRow.setSetting(&text);
		QLineEdit* textEdit = textRow.findChild<QLineEdit*>();
		TEST_ASSERT(textEdit && textEdit->placeholderText() == "empty");
	}

	TEST_FUNCTION(description)
	{
		TEST_START;
		app();

		AppSettings::Setting setting("Drehen", QKeySequence("Ctrl+R"));
		setting.setDescription("edit.rotate: rotates the selection");
		TEST_ASSERT(setting.getDescription() == "edit.rotate: rotates the selection");

		AppSettings::UI::SettingsWidget row;
		row.setSetting(&setting);
		QLabel* label = row.findChild<QLabel*>(QString(), Qt::FindDirectChildrenOnly);
		AppSettings::UI::DynamicInputWidget* input = row.findChild<AppSettings::UI::DynamicInputWidget*>();
		TEST_ASSERT(label && label->toolTip() == setting.getDescription());
		TEST_ASSERT(input && input->toolTip() == setting.getDescription());

		TEST_ASSERT(row.matchesFilter("edit.rotate"));
		TEST_ASSERT(row.matchesFilter("ROTATES"));
		TEST_ASSERT(row.matchesFilter("Drehen"));
		TEST_ASSERT(!row.matchesFilter("delete"));
	}

	TEST_FUNCTION(alignedRows)
	{
		TEST_START;
		app();

		KeyGroup group;
		TestEditor editor;
		editor.setGroups({ &group });
		editor.resize(800, 400);
		editor.show();
		editor.setInputMinimumWidth(220);
		TEST_ASSERT(editor.getInputMinimumWidth() == 220);
		QApplication::processEvents();

		QList<AppSettings::UI::DynamicInputWidget*> inputs = editor.findChildren<AppSettings::UI::DynamicInputWidget*>();
		TEST_ASSERT(inputs.size() == 2);
		if (inputs.size() != 2)
			return;
		for (AppSettings::UI::DynamicInputWidget* input : inputs)
			TEST_ASSERT(input->width() == 220);
		const int right0 = inputs[0]->mapTo(&editor, QPoint(inputs[0]->width(), 0)).x();
		const int right1 = inputs[1]->mapTo(&editor, QPoint(inputs[1]->width(), 0)).x();
		TEST_ASSERT(right0 == right1);

		// 0 restores the default layout
		editor.setInputMinimumWidth(0);
		TEST_ASSERT(inputs[0]->maximumWidth() == QWIDGETSIZE_MAX);
		editor.hide();
	}

	TEST_FUNCTION(sections)
	{
		TEST_START;
		app();

		Group root("WireStyles");
		Group bit("Bit");
		Group integer("Int");
		bit.m_value.setName("BitWidth");
		integer.m_value.setName("IntWidth");
		bit.setDisplayAsSection(true);
		integer.setDisplayAsSection(true);
		TEST_ASSERT(bit.isDisplayedAsSection());
		root.addGroup(bit);
		root.addGroup(integer);
		integer.m_value.setValue(5);

		TestEditor editor;
		editor.setGroups({ &root });
		editor.show();
		QApplication::processEvents();

		// One tree node, two collapsed headers on its page
		QTreeWidget* tree = editor.findChild<QTreeWidget*>("group_treeWidget");
		TEST_ASSERT(tree && tree->topLevelItemCount() == 1 && tree->topLevelItem(0)->childCount() == 0);
		QToolButton* bitHeader = editor.findChild<QToolButton*>("section_Bit");
		QToolButton* intHeader = editor.findChild<QToolButton*>("section_Int");
		TEST_ASSERT(bitHeader && intHeader);
		if (!bitHeader || !intHeader)
			return;
		TEST_ASSERT(!bitHeader->isChecked() && !intHeader->isChecked());
		auto rowVisible = [&editor](const QString& name)
			{
				for (QLabel* label : editor.findChildren<QLabel*>())
				{
					if (label->text() == name)
						return label->isVisible();
				}
				return false;
			};
		TEST_ASSERT(rowVisible("Value"));
		TEST_ASSERT(!rowVisible("IntWidth"));

		// Expanding shows the rows
		bitHeader->setChecked(true);
		TEST_ASSERT(rowVisible("BitWidth"));

		// The filter searches collapsed sections and expands the one with a match
		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		filter->setText("IntWidth");
		TEST_ASSERT(intHeader->isChecked());
		TEST_ASSERT(intHeader->isVisible());
		TEST_ASSERT(rowVisible("IntWidth"));
		TEST_ASSERT(!bitHeader->isVisible());
		TEST_ASSERT(!rowVisible("Value"));
		filter->clear();
		TEST_ASSERT(bitHeader->isVisible());
		TEST_ASSERT(rowVisible("Value"));

		// Reset group and save include the section rows
		click(editor, "resetGroup_pushButton");
		click(editor, "save_pushButton");
		TEST_ASSERT(editor.m_errors.isEmpty());
		TEST_ASSERT(integer.m_value.getValue().toInt() == 1);
	}

	TEST_FUNCTION(sectionAmpersand)
	{
		TEST_START;
		app();

		Group root("Root");
		Group section("A & B");
		section.setKey("ab");
		section.setDisplayAsSection(true);
		root.addGroup(section);

		TestEditor editor;
		editor.setGroups({ &root });
		editor.show();
		QToolButton* header = editor.findChild<QToolButton*>("section_ab");
		TEST_ASSERT(header);
		if (!header)
			return;
		// "&&" shows as "A & B" and gives no Alt shortcut
		TEST_ASSERT(header->text() == "A && B");
		TEST_ASSERT(QKeySequence::mnemonic(header->text()).isEmpty());
		editor.hide();
	}

	TEST_FUNCTION(sectionExpanded)
	{
		TEST_START;
		app();

		Group root("Root");
		Group open("Open");
		Group closed("Closed");
		open.m_value.setName("OpenValue");
		closed.m_value.setName("ClosedValue");
		open.setDisplayAsSection(true);
		closed.setDisplayAsSection(true);
		open.setSectionExpanded(true);
		TEST_ASSERT(open.isSectionExpanded() && !closed.isSectionExpanded());
		root.addGroup(open);
		root.addGroup(closed);

		TestEditor editor;
		editor.setGroups({ &root });
		editor.show();
		QApplication::processEvents();
		QToolButton* openHeader = editor.findChild<QToolButton*>("section_Open");
		QToolButton* closedHeader = editor.findChild<QToolButton*>("section_Closed");
		TEST_ASSERT(openHeader && closedHeader);
		if (!openHeader || !closedHeader)
			return;
		TEST_ASSERT(openHeader->isChecked() && openHeader->arrowType() == Qt::DownArrow);
		TEST_ASSERT(!closedHeader->isChecked());
		bool openVisible = false;
		bool closedVisible = true;
		for (QLabel* label : editor.findChildren<QLabel*>())
		{
			if (label->text() == "OpenValue")
				openVisible = label->isVisible();
			if (label->text() == "ClosedValue")
				closedVisible = label->isVisible();
		}
		TEST_ASSERT(openVisible && !closedVisible);

		// Style hook and bold text
		TEST_ASSERT(openHeader->property("sectionHeader").toBool());
		TEST_ASSERT(openHeader->font().bold());
		editor.hide();
	}

	TEST_FUNCTION(filterTree)
	{
		TEST_START;
		app();

		Group root("General");
		Group keys("Keys");
		Group other("Other");
		Group view("View");
		root.m_value.setName("Speed");
		keys.m_value.setName("Zoom");
		other.m_value.setName("Colour");
		view.m_value.setName("Pan");
		view.setDisplayAsSection(true);
		root.addGroup(keys);
		root.addGroup(other);
		other.addGroup(view);

		TestEditor editor;
		editor.setGroups({ &root });
		editor.show();
		QApplication::processEvents();
		QTreeWidget* tree = editor.findChild<QTreeWidget*>("group_treeWidget");
		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		TEST_ASSERT(tree && filter);
		if (!tree || !filter)
			return;
		QTreeWidgetItem* rootItem = tree->topLevelItem(0);
		QTreeWidgetItem* keysItem = rootItem->child(0);
		QTreeWidgetItem* otherItem = rootItem->child(1);
		auto rowVisible = [&editor](const QString& name)
			{
				for (QLabel* label : editor.findChildren<QLabel*>())
				{
					if (label->text() == name)
						return label->isVisible();
				}
				return false;
			};

		// Default: only the shown page is filtered, the text is trimmed
		filter->setText("Zoom ");
		TEST_ASSERT(!keysItem->isHidden() && !otherItem->isHidden());
		TEST_ASSERT(tree->currentItem() == rootItem || rootItem->isSelected());
		TEST_ASSERT(!rowVisible("Speed"));
		filter->clear();

		// Whole tree: non-matching groups are hidden, the first match is selected
		editor.setFilterWholeTree(true);
		TEST_ASSERT(editor.isFilterWholeTree());
		filter->setText("Zoom ");
		TEST_ASSERT(!rootItem->isHidden()); // parent of a match
		TEST_ASSERT(!keysItem->isHidden() && otherItem->isHidden());
		TEST_ASSERT(tree->currentItem() == keysItem);
		TEST_ASSERT(rowVisible("Zoom"));

		// A section title matches: its page is selected and the section shows all rows
		filter->setText("view");
		TEST_ASSERT(!otherItem->isHidden() && keysItem->isHidden());
		TEST_ASSERT(tree->currentItem() == otherItem);
		TEST_ASSERT(rowVisible("Pan"));
		TEST_ASSERT(!rowVisible("Colour"));

		filter->clear();
		TEST_ASSERT(!keysItem->isHidden() && !otherItem->isHidden());
		editor.hide();
	}

	TEST_FUNCTION(rowHooks)
	{
		TEST_START;
		app();

		QTemporaryDir dir;
		Owner owner(dir.path(), "Hooks");
		Group child("Child");
		owner.m_group.addGroup(child);

		TestEditor editor;
		QPushButton* footer = new QPushButton("Reset all");
		editor.setGroupFooter(&owner.m_group, footer);
		TEST_ASSERT(footer->parent() != nullptr);

		int created = 0;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::rowCreated,
			[&created, &owner](AppSettings::ISetting* setting, AppSettings::ISettingsWidget* row)
			{
				++created;
				AppSettings::UI::SettingsWidget* w = dynamic_cast<AppSettings::UI::SettingsWidget*>(row);
				if (setting != &owner.m_group.m_value || !w)
					return;
				// Replace the input: the app's own editor writes through the hidden input widget
				w->getInputWidget()->hide();
				QPushButton* custom = new QPushButton("Set 7", w);
				w->getLayout()->insertWidget(2, custom);
				QObject::connect(custom, &QPushButton::clicked, w, [w] { w->getInputWidget()->setValue(7); });
			});

		editor.setGroups({ &owner.m_group });
		editor.show();
		QApplication::processEvents();
		TEST_ASSERT(created == 1);
		TEST_ASSERT(footer->isVisible());

		QPushButton* custom = nullptr;
		for (QPushButton* b : editor.findChildren<QPushButton*>())
		{
			if (b->text() == "Set 7")
				custom = b;
		}
		TEST_ASSERT(custom && custom->isVisible());
		if (!custom)
			return;
		custom->click();

		// The footer hides with its page
		TEST_ASSERT(editor.selectGroup(&child));
		TEST_ASSERT(created == 2);
		TEST_ASSERT(!footer->isVisible());
		TEST_ASSERT(editor.selectGroup(&owner.m_group));
		TEST_ASSERT(footer->isVisible());

		click(editor, "save_pushButton");
		TEST_ASSERT(owner.m_group.m_value.getValue().toInt() == 7);

		// nullptr gives the footer back
		editor.setGroupFooter(&owner.m_group, nullptr);
		TEST_ASSERT(footer->parent() == nullptr);
		delete footer;
	}

	TEST_FUNCTION(groupPages)
	{
		TEST_START;
		app();

		Group root("Allgemein");
		Group scripts("Skripte");
		root.setKey("general");
		scripts.setKey("scripts");
		root.addGroup(scripts);

		TestEditor editor;
		QLabel* page = new QLabel("custom");
		editor.setGroupPage(&scripts, page, false);
		TEST_ASSERT(page->parent() != nullptr);
		editor.setGroups({ &root });
		editor.show();
		QApplication::processEvents();

		QScrollArea* rows = editor.findChild<QScrollArea*>("scrollArea");
		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		QTreeWidget* tree = editor.findChild<QTreeWidget*>("group_treeWidget");
		TEST_ASSERT(rows && filter && tree);
		if (!rows || !filter || !tree)
			return;
		TEST_ASSERT(tree->topLevelItem(0)->data(0, Qt::UserRole).toString() == "general");
		TEST_ASSERT(tree->topLevelItem(0)->child(0)->data(0, Qt::UserRole).toString() == "scripts");
		TEST_ASSERT(!page->isVisible());

		// Select by key, independent of the (translated) name
		TEST_ASSERT(editor.selectGroup(QString("scripts")));
		TEST_ASSERT(page->isVisible());
		TEST_ASSERT(!rows->isVisible());
		TEST_ASSERT(!filter->isVisible());

		TEST_ASSERT(editor.selectGroup(&root));
		TEST_ASSERT(!page->isVisible());
		TEST_ASSERT(rows->isVisible());
		TEST_ASSERT(filter->isVisible());
		TEST_ASSERT(!editor.selectGroup(QString("missing")));

		// Filter kept on request
		editor.setGroupPage(&scripts, page, true);
		TEST_ASSERT(editor.selectGroup(&scripts));
		TEST_ASSERT(page->isVisible() && filter->isVisible());

		// nullptr gives the page back and shows the rows again
		editor.setGroupPage(&scripts, nullptr);
		TEST_ASSERT(page->parent() == nullptr);
		TEST_ASSERT(rows->isVisible());
		delete page;
		editor.hide();
	}

	TEST_FUNCTION(currentGroup)
	{
		TEST_START;
		app();

		Group root("General");
		Group keys("Keys");
		Group other("Other");
		root.setKey("general");
		keys.setKey("keys");
		other.setKey("other");
		keys.m_value.setName("Zoom");
		root.addGroup(keys);
		root.addGroup(other);

		TestEditor editor;
		QStringList emitted;
		bool getterMatches = true;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::currentGroupChanged,
			[&emitted, &editor, &getterMatches](const QString& key)
			{
				getterMatches &= editor.currentGroupKey() == key;
				emitted << key;
			});
		TEST_ASSERT(editor.currentGroup() == nullptr && editor.currentGroupKey().isEmpty());

		// Opening the editor shows the first group. Reopened 3 times: still one emission per change
		editor.setGroups({ &root });
		for (int i = 0; i < 3; ++i)
		{
			editor.show();
			QApplication::processEvents();
			TEST_ASSERT(emitted == QStringList{ "general" });
			emitted.clear();
			if (i < 2)
				click(editor, "cancel_pushButton");
		}
		TEST_ASSERT(editor.currentGroup() == &root);

		// selectGroup() of the shown group changes nothing
		TEST_ASSERT(editor.selectGroup(&root));
		TEST_ASSERT(emitted.isEmpty());

		TEST_ASSERT(editor.selectGroup(QString("other")));
		TEST_ASSERT(emitted == QStringList{ "other" });
		emitted.clear();

		// A tree click
		QTreeWidget* tree = editor.findChild<QTreeWidget*>("group_treeWidget");
		TEST_ASSERT(tree);
		if (!tree)
			return;
		tree->setCurrentItem(tree->topLevelItem(0));
		TEST_ASSERT(emitted == QStringList{ "general" });
		emitted.clear();

		// The whole-tree filter selects the first match
		editor.setFilterWholeTree(true);
		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		TEST_ASSERT(filter);
		if (!filter)
			return;
		filter->setText("Zoom");
		TEST_ASSERT(emitted == QStringList{ "keys" });
		TEST_ASSERT(editor.currentGroup() == &keys);
		TEST_ASSERT(getterMatches);
		filter->clear();
		editor.hide();
	}

	TEST_FUNCTION(filterSignal)
	{
		TEST_START;
		app();

		Group root("General");
		Group keys("Keys");
		root.setKey("general");
		keys.setKey("keys");
		keys.m_value.setName("Zoom");
		root.addGroup(keys);

		TestEditor editor;
		editor.setGroups({ &root });
		editor.setFilterWholeTree(true);
		editor.show();
		QApplication::processEvents();

		QStringList texts;
		QStringList groups;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::filterChanged,
			[&](const QString& text)
			{
				texts << text;
				groups << editor.currentGroupKey(); // the page switch is already done
			});

		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		TEST_ASSERT(filter);
		if (!filter)
			return;
		filter->setText(" Zoom ");
		TEST_ASSERT(texts == QStringList{ "Zoom" });
		TEST_ASSERT(groups == QStringList{ "keys" });
		TEST_ASSERT(editor.filterText() == "Zoom");

		editor.setFilterText("");
		TEST_ASSERT(texts == (QStringList{ "Zoom", "" }));
		TEST_ASSERT(filter->text().isEmpty() && editor.filterText().isEmpty());
		editor.hide();
	}

	TEST_FUNCTION(inputRebuilt)
	{
		TEST_START;
		app();

		Group group("General");
		TestEditor editor;
		AppSettings::UI::SettingsWidget* row = nullptr;
		int rebuilt = 0;
		QWidget* fieldInHandler = nullptr;
		QObject::connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::rowCreated,
			[&](AppSettings::ISetting*, AppSettings::ISettingsWidget* w)
			{
				row = dynamic_cast<AppSettings::UI::SettingsWidget*>(w);
				if (!row)
					return;
				AppSettings::UI::SettingsWidget* r = row;
				QObject::connect(row, &AppSettings::UI::SettingsWidget::inputRebuilt, [&, r]
					{
						++rebuilt;
						fieldInHandler = r->getInputWidget()->field();
					});
			});
		editor.setGroups({ &group });
		editor.show();
		QApplication::processEvents();
		TEST_ASSERT(row);
		if (!row)
			return;
		AppSettings::UI::DynamicInputWidget* input = row->getInputWidget();
		TEST_ASSERT(qobject_cast<QSpinBox*>(input->field()));

		// Each rebuild emits once, the new field is reachable in the handler
		QPointer<QWidget> before = input->field();
		row->resetToDefault(); // the row's reset button
		TEST_ASSERT(rebuilt == 1 && before.isNull());
		TEST_ASSERT(fieldInHandler && fieldInHandler == input->field());

		click(editor, "resetGroup_pushButton");
		TEST_ASSERT(rebuilt == 2);

		input->setValue(QString("text"));
		TEST_ASSERT(rebuilt == 3);
		TEST_ASSERT(qobject_cast<QLineEdit*>(fieldInHandler) && fieldInHandler == input->field());
		editor.hide();
	}

	TEST_FUNCTION(languageChange)
	{
		TEST_START;
		app();

		class LanguageGroup : public AppSettings::SettingsGroup
		{
		public:
			LanguageGroup()
				: SettingsGroup("Language")
				, m_colour("Colour", QColor(Qt::red))
				, m_key("Key", QKeySequence("Ctrl+A"))
			{
				addSetting(m_colour);
				addSetting(m_key);
			}
			AppSettings::Setting m_colour;
			AppSettings::Setting m_key;
		};
		LanguageGroup group;

		// German source texts, built from code points so this file stays ASCII (ue = U+00FC, ae = U+00E4, oe = U+00F6)
		const QString ue(QChar(0x00FC));
		const QString ae(QChar(0x00E4));
		const QString oe(QChar(0x00F6));

		TEST_ASSERT(AppSettings::installTranslator(QLocale(QLocale::German)));
		TestEditor editor;
		editor.setGroups({ &group });
		editor.show();
		QApplication::processEvents();

		QPushButton* save = editor.findChild<QPushButton*>("save_pushButton");
		QPushButton* cancel = editor.findChild<QPushButton*>("cancel_pushButton");
		QPushButton* resetGroup = editor.findChild<QPushButton*>("resetGroup_pushButton");
		QLineEdit* filter = editor.findChild<QLineEdit*>("filter_lineEdit");
		QToolButton* colourButton = editor.findChild<QToolButton*>("colour_button");
		QToolButton* keyClear = editor.findChild<QToolButton*>("keySequence_clearButton");
		QLineEdit* colourEdit = editor.findChild<QLineEdit*>("colour_lineEdit");
		AppSettings::UI::SettingsWidget* row = editor.findChild<AppSettings::UI::SettingsWidget*>();
		TEST_ASSERT(save && cancel && resetGroup && filter && colourButton && keyClear && colourEdit && row);
		if (!save || !cancel || !resetGroup || !filter || !colourButton || !keyClear || !colourEdit || !row)
			return;
		auto resetTip = [row]
			{
				for (QToolButton* b : row->findChildren<QToolButton*>(QString(), Qt::FindDirectChildrenOnly))
					return b->toolTip();
				return QString();
			};
		TEST_ASSERT(save->text() == "Speichern");
		TEST_ASSERT(resetTip().startsWith("Auf Standardwert zur" + ue + "cksetzen: "));

		// Switch the open editor to English
		TEST_ASSERT(AppSettings::installTranslator(QLocale(QLocale::English)));
		QApplication::processEvents();
		QApplication::processEvents();
		TEST_ASSERT(save->text() == "Save");
		TEST_ASSERT(cancel->text() == "Cancel");
		TEST_ASSERT(resetGroup->text() == "Reset group");
		TEST_ASSERT(filter->placeholderText() == "Filter settings...");
		TEST_ASSERT(resetTip().startsWith("Reset to default: "));
		TEST_ASSERT(colourButton->toolTip() == "Choose colour");
		TEST_ASSERT(keyClear->toolTip() == "Clear shortcut");

		// A rebuilt field gets the current language too
		row->resetToDefault();
		QToolButton* newColourButton = editor.findChild<QToolButton*>("colour_button");
		TEST_ASSERT(newColourButton && newColourButton->toolTip() == "Choose colour");

		// And back to German
		TEST_ASSERT(AppSettings::installTranslator(QLocale(QLocale::German)));
		QApplication::processEvents();
		QApplication::processEvents();
		TEST_ASSERT(save->text() == "Speichern");
		TEST_ASSERT(cancel->text() == "Abbrechen");
		TEST_ASSERT(resetGroup->text() == "Gruppe zur" + ue + "cksetzen");
		TEST_ASSERT(filter->placeholderText() == "Einstellungen filtern...");
		TEST_ASSERT(resetTip().startsWith("Auf Standardwert zur" + ue + "cksetzen: "));
		TEST_ASSERT(editor.findChild<QToolButton*>("colour_button")->toolTip() == "Farbe w" + ae + "hlen");
		TEST_ASSERT(editor.findChild<QToolButton*>("keySequence_clearButton")->toolTip() == "Tastenk" + ue + "rzel l" + oe + "schen");
		TEST_ASSERT(editor.findChild<QLineEdit*>("colour_lineEdit")->placeholderText() == "keine Farbe");
		editor.hide();
	}
};
