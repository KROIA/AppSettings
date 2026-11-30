#pragma once

#include "AppSettings_base.h"
#include <QStringList>
#include <QString>
#include <QVariant>
#include <QJsonValue>

namespace AppSettings
{
	/// <summary>
	/// A selection can be used to select one option out of a list of possible options.
	/// It contains a list of possible options which each are strings.
	/// Only one can be selected at a time.
	/// </summary>
	class APP_SETTINGS_API Selection
	{
		
	public:
		Selection();
		Selection(const Selection& other);
		/// <summary>
		/// Creates a selection where the labels are equal to the values.
		/// </summary>
		Selection(const QStringList& selection);
		Selection(const QStringList& selection, size_t currentIndex);

		/// <summary>
		/// Creates a selection with stable values (saved to file) and displayed labels.
		/// If the sizes differ, the labels are set equal to the values.
		/// </summary>
		Selection(const QStringList& values, const QStringList& labels, size_t currentIndex = 0);

		/// <summary>
		/// Compares the values and the selected index. Labels are presentation only.
		/// </summary>
		bool operator==(const Selection& other) const;
		bool operator!=(const Selection& other) const;

		bool select(size_t index);

		/// <summary>
		/// Selects the entry with the given value, or if none matches, with the given label.
		/// </summary>
		bool select(const QString& element);

		size_t getSelectedIndex() const { return m_selectedIndex; }
		/// <returns>The label of the selected entry</returns>
		const QString& getSelected() const { return m_labels[m_selectedIndex]; }
		const QString& getSelectedValue() const { return m_values[m_selectedIndex]; }

		/// <returns>The displayed labels</returns>
		const QStringList& getSelection() const { return m_labels; }
		const QStringList& getValues() const { return m_values; }

		/// <summary>
		/// Replaces the displayed labels, e.g. after a language change.
		/// </summary>
		/// <returns>false and no change if the size differs from the number of values</returns>
		bool setLabels(const QStringList& labels);

		/// <summary>
		/// Interface to save the selection to a json file. Saves the selected value.
		/// </summary>
		QJsonValue toJson() const;

		/// <summary>
		/// Loads the selected value. The option list of this selection is kept.
		/// Also reads the old format {"selection":[...],"selected":"x"}.
		/// </summary>
		/// <returns>false if the value is unknown or invalid; the selection is unchanged</returns>
		bool fromJson(const QJsonValue& value);
	private:
		QStringList m_values;
		QStringList m_labels;
		size_t m_selectedIndex;
	};
}

Q_DECLARE_METATYPE(AppSettings::Selection)
