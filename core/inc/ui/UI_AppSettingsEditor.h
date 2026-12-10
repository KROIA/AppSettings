#pragma once

#include "AppSettings_base.h"
#include <QWidget>

#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QScrollArea>
#include <QToolButton>
#include <unordered_map>
#include <memory>
#include <QPointer>

#include "ISettingsWidget.h"

QT_BEGIN_NAMESPACE
namespace Ui { class UI_AppSettingsEditor; }
QT_END_NAMESPACE

namespace AppSettings
{
	class SettingsGroup;
	class ISetting;
	class ApplicationSettings;
	namespace UI
	{
		class APP_SETTINGS_API UI_AppSettingsEditor : public QWidget
		{
			Q_OBJECT

		public:
			UI_AppSettingsEditor(QWidget* parent = nullptr);
			~UI_AppSettingsEditor();

			/// <summary>
			/// Selects the root groups the editor shows and validates.
			/// An empty list (default) means all root groups.
			/// A visible editor rebuilds its tree.
			/// </summary>
			/// <param name="groups">Root groups to show. They must outlive the editor.</param>
			void setGroups(const std::vector<SettingsGroup*>& groups);

			/// <summary>
			/// Gets the groups set by setGroups().
			/// </summary>
			/// <returns>The chosen root groups, empty if all root groups are shown</returns>
			const std::vector<SettingsGroup*>& getGroups() const;

			/// <summary>
			/// Gets the ApplicationSettings instances which own at least one of the given groups.
			/// Each instance is listed once.
			/// </summary>
			static std::vector<ApplicationSettings*> getOwners(const std::vector<SettingsGroup*>& groups);

			/// <summary>
			/// Lines up the rows of single settings: the label is left-aligned and takes the free space,
			/// the input gets this width and sits with the reset button on the right edge,
			/// so all inputs share the same width and right edge.
			/// 0 (default) keeps the default row layout.
			/// </summary>
			/// <param name="width">Width of the input fields in pixels, 0 for the default layout</param>
			void setInputMinimumWidth(int width);

			/// <summary>
			/// Gets the width set by setInputMinimumWidth().
			/// </summary>
			/// <returns>The input width, 0 for the default layout</returns>
			int getInputMinimumWidth() const;

			/// <summary>
			/// Shows a widget of the application in place of the row list while the group is selected.
			/// The editor takes ownership of the page (it is deleted with the editor).
			/// A new page or nullptr removes the old page from the editor and gives it back to the caller (parent nullptr).
			/// The group's own settings are not shown as rows while it has a page.
			/// </summary>
			/// <param name="group">Group whose page is replaced</param>
			/// <param name="page">Widget to show, nullptr to show the rows again</param>
			/// <param name="showFilter">True to keep the filter field visible on this page</param>
			void setGroupPage(SettingsGroup* group, QWidget* page, bool showFilter = false);

			/// <summary>
			/// Selects the group's node in the tree and shows its page.
			/// The tree exists while the editor is visible (it is built when shown).
			/// Each tree item also holds the group key as Qt::UserRole data.
			/// </summary>
			/// <param name="group">Group to show</param>
			/// <returns>True, if the group has a node in the tree</returns>
			bool selectGroup(const SettingsGroup* group);

			/// <summary>
			/// Selects the group with the given stable key (SettingsGroup::getKey()), independent of its translated name.
			/// </summary>
			/// <param name="key">Key of the group</param>
			/// <returns>True, if a group with this key has a node in the tree</returns>
			bool selectGroup(const QString& key);

			/// <summary>
			/// Gets the group whose rows or page are shown.
			/// </summary>
			/// <returns>The shown group, nullptr while the editor is closed</returns>
			SettingsGroup* currentGroup() const;

			/// <summary>
			/// Gets the key (SettingsGroup::getKey()) of the shown group.
			/// </summary>
			/// <returns>The key, empty while no group is shown</returns>
			QString currentGroupKey() const;

			/// <summary>
			/// True: the filter field searches all groups. Tree items of groups without a match are hidden
			/// (a parent stays visible if a child matches) and, if the shown group has no match, the first
			/// matching group is selected. A group matches by its name, a row, or a section title or row.
			/// Groups with a custom page match by their name only. False (default): only the shown page is filtered.
			/// </summary>
			/// <param name="wholeTree">True to filter the whole tree</param>
			void setFilterWholeTree(bool wholeTree);

			/// <summary>
			/// Gets the value set by setFilterWholeTree().
			/// </summary>
			/// <returns>True, if the filter searches the whole tree</returns>
			bool isFilterWholeTree() const;

			/// <summary>
			/// Gets the text of the filter field, trimmed as the editor uses it.
			/// </summary>
			/// <returns>The filter text</returns>
			QString filterText() const;

			/// <summary>
			/// Writes the filter field. The editor filters and emits filterChanged() as if the user typed it.
			/// </summary>
			/// <param name="text">New filter text</param>
			void setFilterText(const QString& text);

			/// <summary>
			/// Shows a widget of the application below the rows and sections of the group's page
			/// (e.g. a "Reset all shortcuts" button). It is hidden while another group is shown.
			/// The editor takes ownership of the footer (it is deleted with the editor).
			/// A new footer or nullptr removes the old one from the editor and gives it back to the caller (parent nullptr).
			/// Not shown on a group with a custom page (setGroupPage()).
			/// </summary>
			/// <param name="group">Group whose footer is replaced</param>
			/// <param name="footer">Widget to show, nullptr for none</param>
			void setGroupFooter(SettingsGroup* group, QWidget* footer);

		signals:
			/// <summary>
			/// Emitted after the editor created the row of a setting, before it is shown.
			/// Rows are created when their page is first shown after the editor was opened.
			/// For a Setting the row is a SettingsWidget: getInputWidget() and getLayout() let the
			/// application add widgets next to the input or replace it (hide it and write the value with
			/// getInputWidget()->setValue(), it is still what Save stores).
			/// </summary>
			/// <param name="setting">The setting of the row</param>
			/// <param name="row">The new row widget</param>
			void rowCreated(AppSettings::ISetting* setting, AppSettings::ISettingsWidget* row);

			/// <summary>
			/// Emitted once after another group's rows or page are shown: on a tree click, selectGroup(),
			/// the first group when the editor is opened, and the whole-tree filter selecting a match.
			/// </summary>
			/// <param name="key">Key (SettingsGroup::getKey()) of the shown group</param>
			void currentGroupChanged(const QString& key);

			/// <summary>
			/// Emitted once per change of the filter field, after the editor applied the filter
			/// (and, with setFilterWholeTree(true), after it selected another group).
			/// A custom page with a visible filter field (setGroupPage()) can filter itself here.
			/// </summary>
			/// <param name="text">The filter text, trimmed (filterText())</param>
			void filterChanged(const QString& text);

		signals:
			/// <summary>
			/// Emitted after the settings were saved by the Save button.
			/// </summary>
			void saved();

			/// <summary>
			/// Emitted when the Cancel button is used or the window is closed without saving.
			/// </summary>
			void cancelled();

		protected:
			/// <summary>
			/// Shows a validation message to the user. Overridable so the editor can be tested without a modal box.
			/// </summary>
			/// <param name="message">Text to show</param>
			/// <param name="isError">True for an error which blocks saving, false for a warning</param>
			virtual void showMessage(const QString& message, bool isError);

			/// <summary>
			/// Translates the editor's own texts again on QEvent::LanguageChange (AppSettings::installTranslator()).
			/// </summary>
			void changeEvent(QEvent* event) override;

		private slots:
			void onTreeWidgetSelecionChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous);

			void on_save_pushButton_clicked();
			void on_cancel_pushButton_clicked();
			void on_resetGroup_pushButton_clicked();
			void applyFilter();

		private:
			void closeWindow();
			void showEvent(QShowEvent* event) override;
			void closeEvent(QCloseEvent* event) override;
			std::vector<SettingsGroup*> getEffectiveGroups() const;
			void applySettingGroupsToUI();
			void showSettingsGroup(SettingsGroup* group);
			static std::vector<SettingsGroup*> getSections(const SettingsGroup* group);
			const std::vector<std::shared_ptr<ISettingsWidget>>& getRows(SettingsGroup* group);
			QToolButton* getSectionHeader(SettingsGroup* section);
			bool hasGroupPage(const SettingsGroup* group) const;
			bool groupMatchesFilter(SettingsGroup* group, const QString& text);
			bool filterTree(const QString& text);
			ISettingsWidget* createSettingsWidget(ISetting* setting);
			void addTreeWidgetRecursive(QTreeWidgetItem* parent, std::vector<SettingsGroup*> groups);


			Ui::UI_AppSettingsEditor *ui;
			QTreeWidget* m_treeWidget;
			QScrollArea* m_scrollArea;
			QWidget* m_spacer = nullptr;
			std::vector<SettingsGroup*> m_groups;
			SettingsGroup* m_currentVisibleGroup = nullptr;
			int m_inputMinimumWidth = 0;
			bool m_filterWholeTree = false;

			struct TreeItem
			{
				QTreeWidgetItem* widgetItem;
				SettingsGroup* settingsGroup;
			};
			std::vector<TreeItem> m_treeItems;

			std::unordered_map<SettingsGroup*, std::vector<std::shared_ptr<ISettingsWidget>>> m_listViewWidgets;
			std::unordered_map<SettingsGroup*, std::shared_ptr<QToolButton>> m_sectionHeaders;

			struct GroupPage
			{
				QPointer<QWidget> page;
				bool showFilter;
			};
			std::unordered_map<SettingsGroup*, GroupPage> m_groupPages;
			std::unordered_map<SettingsGroup*, QPointer<QWidget>> m_groupFooters;
		};
	}
}