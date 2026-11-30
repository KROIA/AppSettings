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

	protected:
		QString m_key;
	};
}