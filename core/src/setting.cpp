#include "setting.h"
#include "Utilities.h"
#include <QColor>

namespace AppSettings
{
Setting::Setting()
    : ISetting()
{
    m_parameter.first = "Setting";
}
Setting::Setting(const Setting &other)
    : ISetting()
{
    m_parameter = other.m_parameter;
    m_default = other.m_default;
    m_key = other.m_key;
    m_placeholder = other.m_placeholder;
    m_colourAlpha = other.m_colourAlpha;
}
Setting::Setting(const QString &name, const QVariant &value)
{
    m_parameter.first = name;
    m_parameter.second = value;
    m_default = value;
}
Setting::Setting(const std::pair<QString,QVariant> &setting)
{
    m_parameter = setting;
    m_default = setting.second;
}
Setting::~Setting()
{
}

bool Setting::operator==(const Setting& other)
{
    if(m_parameter.second == other.m_parameter.second)
        return true;
    return false;
}
bool Setting::operator==(const QVariant& otherValue)
{
    if(m_parameter.second == otherValue)
        return true;
    return false;
}
bool Setting::operator!=(const Setting& other)
{
    if(m_parameter.second != other.m_parameter.second)
        return true;
    return false;
}
bool Setting::operator!=(const QVariant& otherValue)
{
    if(m_parameter.second != otherValue)
        return true;
    return false;
}

Setting &Setting::operator=(const Setting &other)
{
    m_placeholder = other.m_placeholder;
    m_colourAlpha = other.m_colourAlpha;
    setName(other.m_parameter.first);
    setValue(other.m_parameter.second);
    m_default = other.m_default;
    m_key = other.m_key;
    return *this;
}
Setting &Setting::operator=(const QVariant &value)
{
    setValue(value);
    return *this;
}
const QVariant &Setting::getValue() const
{
    return m_parameter.second;
}
const QVariant &Setting::getDefaultValue() const
{
    return m_default;
}
void Setting::resetToDefault()
{
    setValue(m_default);
}
bool Setting::isDefault() const
{
    return m_parameter.second == m_default;
}
QString Setting::getName() const
{
    return m_parameter.first;
}
const std::pair<QString,QVariant> &Setting::getPair() const
{
    return m_parameter;
}

QString Setting::toString() const
{
    return m_parameter.first+" = "+m_parameter.second.toString();
}
QDebug operator<<(QDebug debug, const Setting &setting)
{
    debug.nospace() << setting.toString();
    return debug;
}
std::ostream& operator<<(std::ostream& stream, const Setting& setting)
{
    stream << setting.toString().toStdString();
	return stream;
}

void Setting::save(QJsonObject& settings) const
{
    settings[getKey()] = variantToJsonValue(m_parameter.second);
}
bool Setting::load(const QJsonObject& reader)
{
    if (reader.find(getKey()) == reader.end())
    {
        Logger::logError("Unable to read setting: "+ m_parameter.first.toStdString()+" Setting not found");
		return false;
	}
	else
	{
        // The default's type wins, so a setting which already holds a wrong type recovers.
        // The current value is the hint if its type is right: it carries e.g. the current options of a Selection.
        const QVariant& typeHint = (!m_default.isValid() || m_parameter.second.userType() == m_default.userType())
            ? m_parameter.second : m_default;
        const QVariant value = jsonValueToVariant(reader[getKey()], typeHint);
        if (typeHint.isValid() && value.userType() != typeHint.userType())
        {
            Logger::logWarning("Setting " + getKey().toStdString() + ": the stored value has the wrong type. Using the default value.");
            if (m_default.isValid())
                setValue(m_default);
            emit loadFailed();
            return true;
        }
        setValue(value);
		return true;
	}
}

// Removes the alpha of a valid colour, other values stay as they are
static QVariant opaque(const QVariant& value)
{
    if (value.userType() != QMetaType::QColor)
        return value;
    QColor color = value.value<QColor>();
    if (color.isValid())
        color.setAlpha(255);
    return QVariant::fromValue(color);
}

void Setting::setValue(const QVariant &value)
{
    const QVariant v = m_colourAlpha ? value : opaque(value);
    if(m_parameter.second == v) return;
    m_parameter.second = v;
    emit valueChanged();
}
void Setting::setColourAlpha(bool allowed)
{
    m_colourAlpha = allowed;
    if (allowed)
        return;
    m_default = opaque(m_default);
    setValue(m_parameter.second);
}
void Setting::setName(const QString &name)
{
    if(m_parameter.first == name) return;
    if(name == "")
    {
        Logger::logError("Unable to change name from" + m_parameter.first.toStdString()
            + " to " + name.toStdString() + "\nnew name is empty");
        return;
    }
    m_parameter.first = name;
    emit nameChanged();
}
}
