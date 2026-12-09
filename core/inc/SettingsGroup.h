#pragma once

#include "AppSettings_base.h"
#include "ISetting.h"
#include <vector>
#include <functional>
#include <QObject>

namespace AppSettings
{
	class ApplicationSettings;
	namespace UI
	{
		class UI_AppSettingsEditor;
	}
	/// <summary>
	/// Used to combine multiple settings into a single group.
	/// It can also contain other groups.
	/// 
	/// A tree structure can be created by adding groups to groups.
	/// </summary>
	class APP_SETTINGS_API SettingsGroup : public QObject, public IJsonSerializable
	{
		friend ApplicationSettings;
		friend UI::UI_AppSettingsEditor;
		Q_OBJECT
	public:
		/// <summary>
		/// Checks the values of a group.
		/// Returns an empty string if the values are valid, otherwise a message for the user.
		/// </summary>
		using Validator = std::function<QString(const SettingsGroup&)>;

		/// <summary>
		/// Creates a new group with the given name.
		/// </summary>
		/// <param name="name">Name of the settings group</param>
		SettingsGroup(const QString &name);
		SettingsGroup(const SettingsGroup& other) = delete;
		SettingsGroup(const SettingsGroup&& other) = delete;
		virtual ~SettingsGroup();

		/// <summary>
		/// Changes the name of the settings group
		/// </summary>
		/// <param name="name">Name of the settings group</param>
		void setName(const QString &name);

		/// <summary>
		/// Gets the name of the settings group
		/// </summary>
		/// <returns>The name of the settings group</returns>
		const QString &getName() const;

		/// <summary>
		/// Sets a stable key used to save/load this group, independent of the (translatable) name.
		/// An empty key means the key equals the current name.
		/// </summary>
		/// <param name="key">Stable key</param>
		void setKey(const QString& key);

		/// <summary>
		/// Gets the key used to save/load this group.
		/// </summary>
		/// <returns>The stable key, or the name if no key was set</returns>
		QString getKey() const;

		/// <summary>
		/// Shows this group in the editor as a collapsible section on its parent group's page
		/// instead of as a node in the group tree. A section shows its own settings only.
		/// Root groups are always tree nodes. Default: false.
		/// </summary>
		/// <param name="section">True to show the group as a section</param>
		void setDisplayAsSection(bool section);

		/// <summary>
		/// Gets the value set by setDisplayAsSection().
		/// </summary>
		/// <returns>True, if the group is shown as a section of its parent's page</returns>
		bool isDisplayedAsSection() const;

		/// <summary>
		/// Sets whether the section's header is expanded when the editor builds its page. Default: false (collapsed).
		/// Only used if the group is displayed as a section.
		/// </summary>
		/// <param name="expanded">True to show the section open</param>
		void setSectionExpanded(bool expanded) { m_sectionExpanded = expanded; }

		/// <summary>
		/// Gets the value set by setSectionExpanded().
		/// </summary>
		/// <returns>True, if the section starts expanded</returns>
		bool isSectionExpanded() const { return m_sectionExpanded; }

		/// <summary>
		/// Gets the amount of settings in the settings group. (Not including settings in subgroups)
		/// </summary>
		/// <returns>The amount of settings in the settings group</returns>
		size_t getSettingCount() const;

		/// <summary>
		/// Gets the amount of settings groups in the settings group. (Not including subgroups in subgroups)
		/// </summary>
		/// <returns>The amount of settings groups in the settings group</returns>
		size_t getGroupCount() const;

		/// <summary>
		/// Gets the group with the given name.
		/// </summary>
		/// <param name="name">Name of the group</param>
		/// <returns>The group with the given name or nullptr if it does not exist</returns>
		const SettingsGroup* getGroup(const QString& name) const;

		/// <summary>
		/// Gets the group at the given index.
		/// </summary>
		/// <param name="index">Index of the group</param>
		/// <returns>The group with the given name or nullptr if it does not exist</returns>
		const SettingsGroup* getGroup(size_t index) const;

		const std::vector<SettingsGroup*> getGroups() const { return m_groups; }
		
		/// <summary>
		/// Gets the setting with the given name.
		/// </summary>
		/// <param name="name">Name of the setting</param>
		/// <returns>The setting with the given name or nullptr if it does not exist</returns>
		const ISetting* getSetting(const QString& name) const;

		/// <summary>
		/// Gets the setting at the given index.
		/// </summary>
		/// <param name="index">Index of the setting</param>
		/// <returns>The setting with the given name or nullptr if it does not exist</returns>
		const ISetting* getSetting(size_t index) const;

		const std::vector<ISetting*>& getSettings() const { return m_settings; }

		/// <summary>
		/// Resets all settings of this group to their default values.
		/// </summary>
		/// <param name="recursive">If true, the settings of all subgroups are reset too</param>
		void resetToDefault(bool recursive = true);

		/// <summary>
		/// Sets the validator of this group. The editor calls it before it saves.
		/// An empty validator removes the check.
		/// </summary>
		/// <param name="validator">Function which returns an empty string if the group is valid, otherwise a message</param>
		void setValidator(Validator validator);

		/// <summary>
		/// Runs the validator of this group, then the validators of all subgroups (recursive).
		/// </summary>
		/// <returns>The first non-empty message, or an empty string if all groups are valid</returns>
		QString validate() const;

		/// <summary>
		/// Sets the warning validator of this group. Its messages are shown by the editor on Save,
		/// but they do not block saving. An empty validator removes the check.
		/// </summary>
		/// <param name="validator">Function which returns an empty string if there is nothing to warn about, otherwise a message</param>
		void setWarningValidator(Validator validator);

		/// <summary>
		/// Runs the warning validator of this group, then those of all subgroups (recursive).
		/// </summary>
		/// <returns>All non-empty messages joined by newline, or an empty string if there are no warnings</returns>
		QString validateWarnings() const;

		/// <summary>
		/// Serializes the group to a string with the format:
		/// "{ name
		///		[0] name1 = value1
		///		[1] name2 = value2
		///     {  name
		///			[0] name1 = value1
		///			[1] name2 = value2
		///     }
		///  }"
		/// </summary>
		/// <returns>The serialized settins</returns>
		QString toString() const;

		/// <summary>
		/// Prints the group to the QT-debug console in the same form as this->toString()
		/// Usage:
		///     Setting mySetting();
		///     qDebug() << mySetting;
		/// </summary>
		/// <param name="debug"></param>
		/// <param name="group"></param>
		/// <returns></returns>
		friend QDebug operator<<(QDebug debug, const SettingsGroup& group);

		/// <summary>
		/// Prints the group to the std::ostream in the same form as this->toString()
		/// Usage:
		/// Setting mySetting();
		/// std::cout << mySetting;
		/// </summary>
		/// <param name="stream"></param>
		/// <param name="group"></param>
		/// <returns></returns>
		friend std::ostream& operator<<(std::ostream& stream, const SettingsGroup& group);

	signals:
		/// <summary>
		/// Signal emitted when the name of the settings group is changed
		/// </summary>
		/// <param name="name">New name of the settings group</param>
		void nameChanged(const QString& name);

	protected:
		/// <summary>
		/// Adds a setting to the settings group.
		/// </summary>
		/// <param name="setting">Setting to add to the settings group</param>
		void addSetting(ISetting& setting);

		/// <summary>
		/// Adds a settings group to the settings group.
		/// </summary>
		/// <param name="group">Group to add to the settings group</param>
		void addGroup(SettingsGroup& group);

		/// <summary>
		/// Saves the setting group to the given json object.
		/// </summary>
		/// <param name="settings">QJsonObject container to save the settings</param>
		void save(QJsonObject& settings) const override;

		/// <summary>
		/// Loads the settings back from the given json object.
		/// </summary>
		/// <param name="reader">QJsonObject container to load the settings</param>
		/// <returns></returns>
		bool load(const QJsonObject& reader) override;
	private:
		
		/// <summary>
		/// Gets the key of the settings group, used to save the settings to a json object.
		/// </summary>
		/// <returns>A string containing the name and _Group: name_Group</returns>
		QString getGroupKey() const;

		QString toString_internal(int tabs) const;

		void addToRootGroups();
		void removeFromRootGroups();

		static std::vector<SettingsGroup*> &getRootGroups();
		

		QString m_name;
		QString m_key;
		std::vector<ISetting*> m_settings;
		std::vector<SettingsGroup*> m_groups;
		Validator m_validator;
		Validator m_warningValidator;
		bool m_displayAsSection = false;
		bool m_sectionExpanded = false;
	};
}