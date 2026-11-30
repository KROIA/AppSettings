#pragma once

#include "AppSettings_base.h"
#include <QWidget>

#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QScrollArea>
#include <unordered_map>
#include <memory>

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
			ISettingsWidget* createSettingsWidget(ISetting* setting);
			void addTreeWidgetRecursive(QTreeWidgetItem* parent, std::vector<SettingsGroup*> groups);


			Ui::UI_AppSettingsEditor *ui;
			QTreeWidget* m_treeWidget;
			QScrollArea* m_scrollArea;
			QWidget* m_spacer = nullptr;
			std::vector<SettingsGroup*> m_groups;
			SettingsGroup* m_currentVisibleGroup = nullptr;

			struct TreeItem
			{
				QTreeWidgetItem* widgetItem;
				SettingsGroup* settingsGroup;
			};
			std::vector<TreeItem> m_treeItems;

			std::unordered_map<SettingsGroup*, std::vector<std::shared_ptr<ISettingsWidget>>> m_listViewWidgets;
		};
	}
}