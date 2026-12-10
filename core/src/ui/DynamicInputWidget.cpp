#include "ui/DynamicInputWidget.h"

#include "CustomVariants/Selection.h"

#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QDateEdit>
#include <QTimeEdit>
#include <QCheckBox>
#include <QLabel>
#include <QComboBox>
#include <QKeySequenceEdit>
#include <QToolButton>
#include <QHBoxLayout>
#include <QColorDialog>
#include <QEvent>
#include "Utilities.h"
#include <limits>

namespace AppSettings
{
	namespace UI
	{
        DynamicInputWidget::DynamicInputWidget(QWidget* parent) 
            : QWidget(parent) 
        {
            m_layout = new QVBoxLayout(this);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
            m_layout->setMargin(0);
#else
            m_layout->setContentsMargins(0, 0, 0, 0);
#endif
            setLayout(m_layout);
        }

        void DynamicInputWidget::setValue(const QVariant& value)
        {
            // Clear the m_layout before adding new input fields
            clearLayout();
            m_value = value;

            // Check the type of QVariant and create corresponding input field
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
            switch (static_cast<QMetaType::Type>(value.type()))
#else
            switch (static_cast<QMetaType::Type>(value.typeId()))
#endif
            {
                case QMetaType::Int:
                {
                    QSpinBox* spinBox = new QSpinBox(this);
                    connect(spinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [&] {emit valueChanged(); });
                    spinBox->setMinimum(std::numeric_limits<int>::min());
                    spinBox->setMaximum(std::numeric_limits<int>::max());

                    spinBox->setValue(value.toInt());
                    m_layout->addWidget(spinBox);
                    break;
                }
                case QMetaType::Double:
				{
					QDoubleSpinBox* spinBox = new QDoubleSpinBox(this);
					connect(spinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [&] {emit valueChanged(); });
                    spinBox->setMinimum(std::numeric_limits<double>::lowest());
                    spinBox->setMaximum(std::numeric_limits<double>::max());

					spinBox->setValue(value.toDouble());
					m_layout->addWidget(spinBox);
					break;
				}
                case QMetaType::QString:
                {
                    QLineEdit* lineEdit = new QLineEdit(this);
					connect(lineEdit, &QLineEdit::textChanged, this, [&] {emit valueChanged(); });
					lineEdit->setText(value.toString());
					lineEdit->setPlaceholderText(m_placeholder);
					m_layout->addWidget(lineEdit);
					break;
				}
                case QMetaType::QDate:
				{
				    QDateEdit* dateEdit = new QDateEdit(this);
                    connect(dateEdit, &QDateEdit::dateChanged, this, [&] {emit valueChanged(); });
                    dateEdit->setDate(value.toDate());
                    m_layout->addWidget(dateEdit);
                    break;
                }
                case QMetaType::QTime:
                {
                    QTimeEdit* timeEdit = new QTimeEdit(this);
                    connect(timeEdit, &QTimeEdit::timeChanged, this, [&] {emit valueChanged(); });
                    timeEdit->setTime(value.toTime());
                    m_layout->addWidget(timeEdit);
                    break;
                }
                case QMetaType::QDateTime:
                {
                    QDateTimeEdit* dateTimeEdit = new QDateTimeEdit(this);
                    connect(dateTimeEdit, &QDateTimeEdit::dateTimeChanged, this, [&] {emit valueChanged(); });
                    dateTimeEdit->setDateTime(value.toDateTime());
                    m_layout->addWidget(dateTimeEdit);
                    break;
                }
                case QMetaType::Bool:
				{
                    QCheckBox* checkBox = new QCheckBox(this);
				    // Qt 6.9 deprecated QCheckBox::stateChanged(int) in favour of
				    // checkStateChanged(Qt::CheckState). The slot ignores the argument,
				    // so only the signal has to be selected.
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
				    connect(checkBox, &QCheckBox::checkStateChanged, this, [&] {emit valueChanged(); });
#else
				    connect(checkBox, &QCheckBox::stateChanged, this, [&] {emit valueChanged(); });
#endif
				    checkBox->setChecked(value.toBool());
				    m_layout->addWidget(checkBox);
				    break;
				}
				case QMetaType::QKeySequence:
				{
					// Container with the edit and a clear button, so "no shortcut" can be set.
					// getValue() reads m_keyEdit.
					QWidget* container = new QWidget(this);
					QHBoxLayout* hLayout = new QHBoxLayout(container);
					hLayout->setContentsMargins(0, 0, 0, 0);
					QKeySequenceEdit* keyEdit = new QKeySequenceEdit(value.value<QKeySequence>(), container);
					m_keyEdit = keyEdit;
					QToolButton* clearButton = new QToolButton(container);
					clearButton->setObjectName("keySequence_clearButton");
					clearButton->setText("X");
					hLayout->addWidget(keyEdit);
					hLayout->addWidget(clearButton);
					connect(keyEdit, &QKeySequenceEdit::keySequenceChanged, this, [this] {emit valueChanged(); });
					connect(clearButton, &QToolButton::clicked, this, [this, keyEdit]
						{
							keyEdit->clear();
							emit valueChanged();
						});
					m_layout->addWidget(container);
					break;
				}
				case QMetaType::QColor:
				{
					// Swatch button (opens QColorDialog), text field "#rrggbb" and a clear button for "no colour".
					// getValue() reads m_colourEdit. The object names are only for styling.
					QWidget* container = new QWidget(this);
					QHBoxLayout* hLayout = new QHBoxLayout(container);
					hLayout->setContentsMargins(0, 0, 0, 0);
					QToolButton* colorButton = new QToolButton(container);
					colorButton->setObjectName("colour_button");
					QLineEdit* lineEdit = new QLineEdit(colorToText(value.value<QColor>()), container);
					lineEdit->setObjectName("colour_lineEdit");
					m_colourEdit = lineEdit;
					QToolButton* clearButton = new QToolButton(container);
					clearButton->setObjectName("colour_clearButton");
					clearButton->setText("X");
					hLayout->addWidget(colorButton);
					hLayout->addWidget(lineEdit, 1);
					hLayout->addWidget(clearButton);

					auto updateSwatch = [colorButton, lineEdit]
						{
							const QColor color(lineEdit->text());
							colorButton->setStyleSheet(color.isValid() ? QString("background-color: %1;").arg(color.name()) : QString());
						};
					updateSwatch();
					connect(lineEdit, &QLineEdit::textChanged, this, [this, updateSwatch]
						{
							updateSwatch();
							emit valueChanged();
						});
					connect(colorButton, &QToolButton::clicked, this, [this, lineEdit]
						{
							const QColor color = QColorDialog::getColor(QColor(lineEdit->text()), this, QString(),
								m_colourAlpha ? QColorDialog::ShowAlphaChannel : QColorDialog::ColorDialogOptions());
							if (color.isValid())
								lineEdit->setText(colorToText(color));
						});
					connect(clearButton, &QToolButton::clicked, lineEdit, &QLineEdit::clear);
					m_layout->addWidget(container);
					break;
				}
				default:
                {
                    if (value.canConvert<Selection>())
                    {
                        Selection selection = value.value<Selection>();
                        QComboBox* comboBox = new QComboBox(this);
                        comboBox->addItems(selection.getSelection());
                        comboBox->setCurrentIndex(selection.getSelectedIndex());
                        connect(comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {emit valueChanged(); });
                        m_layout->addWidget(comboBox);
                    }
                    else
                    {
                        QLabel* unsupportedLabel = new QLabel("Unsupported type", this);
                        m_layout->addWidget(unsupportedLabel);
                    }
                    break;
                }
            }
            retranslate();
            emit inputRebuilt();
        }

        void DynamicInputWidget::retranslate()
        {
            // The fields are found by object name: only the key sequence and colour inputs have own texts
            if (QToolButton* button = findChild<QToolButton*>("keySequence_clearButton"))
                button->setToolTip(tr("Tastenkürzel löschen"));
            if (QToolButton* button = findChild<QToolButton*>("colour_button"))
                button->setToolTip(tr("Farbe wählen"));
            if (QToolButton* button = findChild<QToolButton*>("colour_clearButton"))
                button->setToolTip(tr("Farbe löschen"));
            if (m_colourEdit)
                m_colourEdit->setPlaceholderText(m_placeholder.isEmpty() ? tr("keine Farbe") : m_placeholder);
        }

        void DynamicInputWidget::changeEvent(QEvent* event)
        {
            QWidget::changeEvent(event);
            if (event->type() == QEvent::LanguageChange)
                retranslate();
        }

        QWidget* DynamicInputWidget::field() const
        {
            QLayoutItem* item = m_layout->itemAt(0);
            return item ? item->widget() : nullptr;
        }

        QVariant DynamicInputWidget::getValue() const
        {
            // Get the value of the input field
            QVariant value;
            if (m_colourEdit)
            {
                QColor color(m_colourEdit->text()); // Empty or unparsable text = invalid colour
                if (!m_colourAlpha && color.isValid())
                    color.setAlpha(255);
                return QVariant::fromValue(color);
            }
            if (m_keyEdit)
                return QVariant::fromValue(m_keyEdit->keySequence());
            QWidget *inputWidget = field();
            if (QSpinBox* spinBox = qobject_cast<QSpinBox*>(inputWidget))
            {
                value = spinBox->value();
            }
            else if (QDoubleSpinBox* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(inputWidget))
            {
                value = doubleSpinBox->value();
            }
            else if (QLineEdit* lineEdit = qobject_cast<QLineEdit*>(inputWidget))
            {
                value = lineEdit->text();
            }
            else if (QDateEdit* dateEdit = qobject_cast<QDateEdit*>(inputWidget))
            {
                value = dateEdit->date();
            }
            else if (QTimeEdit* timeEdit = qobject_cast<QTimeEdit*>(inputWidget))
            {
                value = timeEdit->time();
            }
            else if (QDateTimeEdit* dateTimeEdit = qobject_cast<QDateTimeEdit*>(inputWidget))
            {
                value = dateTimeEdit->dateTime();
            }
            else if (QCheckBox* checkBox = qobject_cast<QCheckBox*>(inputWidget))
            {
                value = checkBox->isChecked();
            }
            else if (QComboBox* comboBox = qobject_cast<QComboBox*>(inputWidget))
            {
                value = m_value;
                Selection selection = value.value<Selection>();
                selection.select(comboBox->currentIndex());
                value = QVariant::fromValue(selection);
            }
            return value;
        }

        void DynamicInputWidget::setPlaceholder(const QString& placeholder)
        {
            m_placeholder = placeholder;
        }

        void DynamicInputWidget::setColourAlpha(bool allowed)
        {
            m_colourAlpha = allowed;
        }

        void DynamicInputWidget::clearLayout()
        {
            while (QLayoutItem* item = m_layout->takeAt(0)) {
                delete item->widget();
                delete item;
            }
        }

	}
}