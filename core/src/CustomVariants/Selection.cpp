#include "CustomVariants/Selection.h"
#include <QJsonObject>
#include <QJsonArray>

namespace AppSettings
{
	Selection::Selection()
		: m_selectedIndex(0)
	{

	}
	Selection::Selection(const Selection& other)
		: m_values(other.m_values)
		, m_labels(other.m_labels)
		, m_selectedIndex(other.m_selectedIndex)
	{

	}
	Selection::Selection(const QStringList& selection)
		: m_values(selection)
		, m_labels(selection)
		, m_selectedIndex(0)
	{

	}
	Selection::Selection(const QStringList& selection, size_t currentIndex)
		: Selection(selection, selection, currentIndex)
	{

	}
	Selection::Selection(const QStringList& values, const QStringList& labels, size_t currentIndex)
		: m_values(values)
		, m_labels(labels.size() == values.size() ? labels : values)
		, m_selectedIndex(currentIndex)
	{
		if (m_selectedIndex >= (size_t)m_values.size())
			m_selectedIndex = m_values.isEmpty() ? 0 : (size_t)m_values.size() - 1;
	}

	bool Selection::operator==(const Selection& other) const
	{
		return m_selectedIndex == other.m_selectedIndex && m_values == other.m_values;
	}
	bool Selection::operator!=(const Selection& other) const
	{
		return !operator==(other);
	}

	bool Selection::select(size_t index)
	{
		if (index >= (size_t)m_values.size())
			return false;
		m_selectedIndex = index;
		return true;
	}
	bool Selection::select(const QString& element)
	{
		int i = m_values.indexOf(element);
		if (i < 0)
			i = m_labels.indexOf(element);
		if (i < 0)
			return false;
		m_selectedIndex = (size_t)i;
		return true;
	}

	bool Selection::setLabels(const QStringList& labels)
	{
		if (labels.size() != m_values.size())
			return false;
		m_labels = labels;
		return true;
	}

	QJsonValue Selection::toJson() const
	{
		QJsonObject obj;
		if (!m_values.isEmpty())
			obj["selected"] = m_values[m_selectedIndex];
		return obj;
	}
	bool Selection::fromJson(const QJsonValue& value)
	{
		if (!value.isObject())
			return false;
		QJsonValue selected = value.toObject()["selected"];
		if (!selected.isString())
			return false;
		int i = m_values.indexOf(selected.toString());
		if (i < 0)
			return false;
		m_selectedIndex = (size_t)i;
		return true;
	}
}
