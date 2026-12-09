#pragma once

#include "AppSettings_base.h"
#include "IJsonSerializable.h"
#include <QObject>
#include <QDebug>
#include <iostream>

namespace AppSettings
{
	class APP_SETTINGS_API ISetting : public QObject, public IJsonSerializable
	{
        Q_OBJECT
	public:
        virtual void setName(const QString& name) = 0;
		virtual QString getName() const = 0;
		virtual QString toString() const = 0;

        /// <summary>
        /// Sets the value back to the default, which is the value the setting was constructed with.
        /// Emits valueChanged().
        /// </summary>
        virtual void resetToDefault() = 0;

        /// <summary>
        /// Sets a stable key used to save/load this setting, independent of the (translatable) name.
        /// An empty key means the key equals the current name.
        /// </summary>
        /// <param name="key">Stable key</param>
        void setKey(const QString& key) { m_key = key; }

        /// <summary>
        /// Gets the key used to save/load this setting.
        /// </summary>
        /// <returns>The stable key, or the name if no key was set</returns>
        QString getKey() const { return m_key.isEmpty() ? getName() : m_key; }

        /// <summary>
        /// Sets a description of the setting. The editor shows it as the tooltip of the row's label and input,
        /// and its filter also searches it. It is not saved.
        /// </summary>
        /// <param name="description">Description text, empty for none</param>
        void setDescription(const QString& description) { m_description = description; }

        /// <summary>
        /// Gets the description set by setDescription().
        /// </summary>
        /// <returns>The description, empty if none was set</returns>
        const QString& getDescription() const { return m_description; }

        /// <summary>
        /// Checks if the current value equals the default value
        /// </summary>
        /// <returns>True, if the value equals the default value</returns>
        virtual bool isDefault() const = 0;




        /// <summary>
        /// Prints the setting to the QT-debug console in the same form as this->toString()
        /// Usage:
        ///     Setting mySetting();
        ///     qDebug() << mySetting;
        /// </summary>
        /// <param name="debug"></param>
        /// <param name="setting"></param>
        /// <returns></returns>
        friend QDebug operator<<(QDebug debug, const ISetting& setting)
        {
            debug.nospace() << setting.toString();
            return debug;
        }

        /// <summary>
        /// Prints the setting to the std::ostream in the same form as this->toString()
        /// Usage:
        /// Setting mySetting();
        /// std::cout << mySetting;
        /// </summary>
        /// <param name="stream"></param>
        /// <param name="setting"></param>
        /// <returns></returns>
        friend std::ostream& operator<<(std::ostream& stream, const ISetting& setting)
        {
            stream << setting.toString().toStdString();
            return stream;
        }

    signals:
        void valueChanged();
        void nameChanged();

        /// <summary>
        /// Emitted by load() when the stored value could not be converted to the setting's type.
        /// The setting was set to its default value instead (and a warning was logged).
        /// </summary>
        void loadFailed();

	protected:
		QString m_key;
		QString m_description;
	};
}