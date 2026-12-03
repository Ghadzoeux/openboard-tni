/*
 * Copyright (C) 2015-2022 Département de l'Instruction Publique (DIP-SEM)
 *
 * Copyright (C) 2013 Open Education Foundation
 *
 * Copyright (C) 2010-2013 Groupement d'Intérêt Public pour
 * l'Education Numérique en Afrique (GIP ENA)
 *
 * This file is part of OpenBoard.
 *
 * OpenBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * OpenBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenBoard. If not, see <http://www.gnu.org/licenses/>.
 */

#include "UBShapeToolButton.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidgetAction>

#include "core/UB.h"
#include "core/UBSettings.h"
#include "board/UBDrawingController.h"

#include "core/memcheck.h"

namespace
{
    const char* kKindKey     = "Board/ShapeKind";
    const char* kRoundedKey  = "Board/ShapeRounded";
    const char* kOutlineKey  = "Board/ShapeOutline";
    const char* kFillKey     = "Board/ShapeFillIndex";

    const int kKindIconSize  = 44;   // boutons de forme, adaptés au stylet
    const int kSwatchSize    = 36;
    const int kButtonIconSize = 28;
}

// ---------------------------------------------------------------------------------------------
// UBShapeOptions
// ---------------------------------------------------------------------------------------------

int UBShapeOptions::kind()
{
    int k = UBSettings::settings()->value(kKindKey, Rectangle).toInt();
    return (k < Rectangle || k > Circle) ? Rectangle : k;
}

void UBShapeOptions::setKind(int kind)
{
    UBSettings::settings()->setValue(kKindKey, kind);
}

bool UBShapeOptions::rounded()
{
    return UBSettings::settings()->value(kRoundedKey, false).toBool();
}

void UBShapeOptions::setRounded(bool rounded)
{
    UBSettings::settings()->setValue(kRoundedKey, rounded);
}

bool UBShapeOptions::outline()
{
    return UBSettings::settings()->value(kOutlineKey, true).toBool();
}

void UBShapeOptions::setOutline(bool outline)
{
    UBSettings::settings()->setValue(kOutlineKey, outline);
}

int UBShapeOptions::fillIndex()
{
    int index = UBSettings::settings()->value(kFillKey, -1).toInt();
    if (index >= UBSettings::settings()->penColors(false).size())
        index = -1;
    return index;
}

void UBShapeOptions::setFillIndex(int index)
{
    UBSettings::settings()->setValue(kFillKey, index);
}

bool UBShapeOptions::effectiveOutline()
{
    return outline() || fillIndex() < 0;
}

QColor UBShapeOptions::fillColor(bool onDarkBackground)
{
    int index = fillIndex();
    if (index < 0)
        return QColor();

    QList<QColor> colors = UBSettings::settings()->penColors(onDarkBackground);
    if (index >= colors.size())
        return QColor();

    QColor color = colors.at(index);
    color.setAlpha(255);
    return color;
}

QPainterPath UBShapeOptions::shapePath(const QPointF& start, const QPointF& end)
{
    QPainterPath path;
    int k = kind();

    QRectF rect;
    if (k == Rectangle)
    {
        rect = QRectF(start, end).normalized();
    }
    else
    {
        // carré et cercle : côté = plus grand déplacement, dans la direction du geste
        qreal dx = end.x() - start.x();
        qreal dy = end.y() - start.y();
        qreal side = qMax(qAbs(dx), qAbs(dy));
        QPointF corner(start.x() + (dx < 0 ? -side : side), start.y() + (dy < 0 ? -side : side));
        rect = QRectF(start, corner).normalized();
    }

    if (rect.width() < 2 && rect.height() < 2)
        return path;

    if (k == Circle)
    {
        path.addEllipse(rect);
    }
    else if (rounded())
    {
        qreal radius = qMin(rect.width(), rect.height()) * 0.2;
        path.addRoundedRect(rect, radius, radius);
    }
    else
    {
        path.addRect(rect);
    }

    return path;
}

// ---------------------------------------------------------------------------------------------
// UBShapeToolButton
// ---------------------------------------------------------------------------------------------

UBShapeToolButton::UBShapeToolButton(QWidget *parent)
    : QToolButton(parent)
    , mMenu(nullptr)
    , mRoundedButton(nullptr)
    , mOutlineButton(nullptr)
{
    setObjectName("ubShapeToolButton");
    setPopupMode(QToolButton::InstantPopup);
    setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    setIconSize(QSize(kButtonIconSize, kButtonIconSize));
    setCheckable(true);

    mMenu = new QMenu(this);
    mMenu->setObjectName("ubShapeToolMenu");

    QWidget* panel = new QWidget(mMenu);
    // état « choisi » bien visible au tableau
    panel->setStyleSheet("QToolButton { border: 1px solid transparent; border-radius: 6px; padding: 2px 6px; }"
                         "QToolButton:checked { background: #bcd6ff; border: 2px solid #2a64c0; }"
                         "QToolButton:disabled { color: #999999; }");
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    // --- choix de la forme ---
    QHBoxLayout* kindLayout = new QHBoxLayout();
    kindLayout->setSpacing(6);
    QStringList kindNames;
    kindNames << tr("Rectangle") << tr("Square") << tr("Circle");
    for (int k = UBShapeOptions::Rectangle; k <= UBShapeOptions::Circle; k++)
    {
        QToolButton* button = new QToolButton(panel);
        button->setCheckable(true);
        button->setAutoRaise(true);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(kKindIconSize, kKindIconSize));
        button->setText(kindNames.at(k));
        button->setMinimumSize(kKindIconSize + 30, kKindIconSize + 26);
        button->setProperty("shapeKind", k);
        connect(button, SIGNAL(clicked()), this, SLOT(kindClicked()));
        kindLayout->addWidget(button);
        mKindButtons.append(button);
    }
    layout->addLayout(kindLayout);

    // --- options ---
    QHBoxLayout* optionLayout = new QHBoxLayout();
    optionLayout->setSpacing(6);

    mRoundedButton = new QToolButton(panel);
    mRoundedButton->setCheckable(true);
    mRoundedButton->setText(tr("Rounded corners"));
    mRoundedButton->setMinimumHeight(44);
    connect(mRoundedButton, SIGNAL(toggled(bool)), this, SLOT(roundedToggled(bool)));
    optionLayout->addWidget(mRoundedButton);

    mOutlineButton = new QToolButton(panel);
    mOutlineButton->setCheckable(true);
    mOutlineButton->setText(tr("Outline"));
    mOutlineButton->setMinimumHeight(44);
    connect(mOutlineButton, SIGNAL(toggled(bool)), this, SLOT(outlineToggled(bool)));
    optionLayout->addWidget(mOutlineButton);

    layout->addLayout(optionLayout);

    // --- remplissage ---
    QLabel* fillLabel = new QLabel(tr("Fill"), panel);
    layout->addWidget(fillLabel);

    QGridLayout* fillGrid = new QGridLayout();
    fillGrid->setSpacing(4);

    QToolButton* none = new QToolButton(panel);
    none->setAutoRaise(true);
    none->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    none->setIconSize(QSize(kSwatchSize, kSwatchSize));
    none->setText(tr("None"));
    none->setProperty("fillIndex", -1);
    connect(none, SIGNAL(clicked()), this, SLOT(fillClicked()));
    fillGrid->addWidget(none, 0, 0, 1, 8, Qt::AlignLeft);
    mFillSwatches.append(none);

    for (int i = 0; i < 16; i++)
    {
        QToolButton* swatch = new QToolButton(panel);
        swatch->setAutoRaise(true);
        swatch->setFixedSize(kSwatchSize + 8, kSwatchSize + 8);
        swatch->setIconSize(QSize(kSwatchSize, kSwatchSize));
        swatch->setProperty("fillIndex", i);
        connect(swatch, SIGNAL(clicked()), this, SLOT(fillClicked()));
        fillGrid->addWidget(swatch, 1 + i / 8, i % 8);
        mFillSwatches.append(swatch);
    }
    layout->addLayout(fillGrid);

    QWidgetAction* panelAction = new QWidgetAction(mMenu);
    panelAction->setDefaultWidget(panel);
    mMenu->addAction(panelAction);
    setMenu(mMenu);

    // les couleurs du remplissage suivent le fond (clair / foncé) et la palette
    connect(mMenu, SIGNAL(aboutToShow()), this, SLOT(refresh()));

    refresh();
}

UBShapeToolButton::~UBShapeToolButton()
{
    // NOOP : les enfants sont détruits avec le parent Qt
}

void UBShapeToolButton::setLabel(const QString& label)
{
    setText(label);
    setToolTip(label);
}

void UBShapeToolButton::displayText(QVariant display)
{
    setToolButtonStyle(display.toBool() ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonIconOnly);
}

void UBShapeToolButton::stylusToolChanged(int tool)
{
    setChecked(tool == UBStylusTool::Shape);
}

void UBShapeToolButton::refresh()
{
    int kind = UBShapeOptions::kind();
    for (int i = 0; i < mKindButtons.size(); i++)
    {
        QToolButton* button = mKindButtons.at(i);
        button->setIcon(kindIcon(button->property("shapeKind").toInt()));
        button->setChecked(button->property("shapeKind").toInt() == kind);
    }

    mRoundedButton->blockSignals(true);
    mRoundedButton->setChecked(UBShapeOptions::rounded());
    mRoundedButton->setEnabled(kind != UBShapeOptions::Circle);
    mRoundedButton->blockSignals(false);

    mOutlineButton->blockSignals(true);
    mOutlineButton->setChecked(UBShapeOptions::effectiveOutline());
    // sans remplissage, le contour est obligatoire
    mOutlineButton->setEnabled(UBShapeOptions::fillIndex() >= 0);
    mOutlineButton->blockSignals(false);

    bool dark = UBSettings::settings()->isDarkBackground();
    QList<QColor> colors = UBSettings::settings()->penColors(dark);
    int fill = UBShapeOptions::fillIndex();

    for (int i = 0; i < mFillSwatches.size(); i++)
    {
        QToolButton* swatch = mFillSwatches.at(i);
        int index = swatch->property("fillIndex").toInt();

        if (index < 0)
        {
            swatch->setIcon(swatchIcon(QColor(Qt::white), fill < 0, true));
        }
        else if (index < colors.size())
        {
            swatch->setEnabled(true);
            swatch->setIcon(swatchIcon(colors.at(index), index == fill, false));
            swatch->setToolTip(colors.at(index).name(QColor::HexRgb).toUpper());
        }
        else
        {
            swatch->setEnabled(false);
            swatch->setIcon(QIcon());
        }
    }

    setIcon(kindIcon(kind));
}

void UBShapeToolButton::kindClicked()
{
    QToolButton* button = qobject_cast<QToolButton*>(sender());
    if (!button)
        return;

    UBShapeOptions::setKind(button->property("shapeKind").toInt());
    activateShapeTool();
    refresh();
    mMenu->hide();
}

void UBShapeToolButton::roundedToggled(bool checked)
{
    UBShapeOptions::setRounded(checked);
    activateShapeTool();
    refresh();
}

void UBShapeToolButton::outlineToggled(bool checked)
{
    UBShapeOptions::setOutline(checked);
    activateShapeTool();
    refresh();
}

void UBShapeToolButton::fillClicked()
{
    QToolButton* swatch = qobject_cast<QToolButton*>(sender());
    if (!swatch)
        return;

    UBShapeOptions::setFillIndex(swatch->property("fillIndex").toInt());
    activateShapeTool();
    refresh();
}

void UBShapeToolButton::activateShapeTool()
{
    UBDrawingController::drawingController()->setStylusTool(UBStylusTool::Shape);
    setChecked(true);
}

QIcon UBShapeToolButton::kindIcon(int kind) const
{
    const int size = kKindIconSize;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    bool dark = UBSettings::settings()->isDarkBackground();
    QColor fill = UBShapeOptions::fillColor(dark);
    bool outline = UBShapeOptions::effectiveOutline();

    painter.setPen(outline ? QPen(Qt::black, 2.5) : QPen(Qt::NoPen));
    painter.setBrush(fill.isValid() ? QBrush(fill) : QBrush(Qt::NoBrush));

    QRectF square(6, 6, size - 12, size - 12);
    if (kind == UBShapeOptions::Circle)
    {
        painter.drawEllipse(square);
    }
    else
    {
        QRectF rect = (kind == UBShapeOptions::Rectangle) ? QRectF(3, 10, size - 6, size - 20) : square;
        if (UBShapeOptions::rounded())
        {
            qreal radius = qMin(rect.width(), rect.height()) * 0.2;
            painter.drawRoundedRect(rect, radius, radius);
        }
        else
        {
            painter.drawRect(rect);
        }
    }

    painter.end();
    return QIcon(pixmap);
}

QIcon UBShapeToolButton::swatchIcon(const QColor& color, bool selected, bool none) const
{
    QPixmap pixmap(kSwatchSize, kSwatchSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRectF rect(3, 3, kSwatchSize - 6, kSwatchSize - 6);
    QColor opaque = color;
    opaque.setAlpha(255);

    painter.setPen(QPen(QColor(90, 90, 90), 1));
    painter.setBrush(opaque);
    painter.drawRoundedRect(rect, 5, 5);

    if (none)
    {
        // case « aucun » : blanche barrée de rouge
        painter.setPen(QPen(QColor(220, 0, 0), 2.5));
        painter.drawLine(rect.bottomLeft() + QPointF(4, -4), rect.topRight() + QPointF(-4, 4));
    }

    if (selected)
    {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::black, 2));
        painter.drawRoundedRect(QRectF(1, 1, kSwatchSize - 2, kSwatchSize - 2), 6, 6);
        painter.setPen(QPen(Qt::white, 1));
        painter.drawRoundedRect(rect, 5, 5);
    }

    painter.end();
    return QIcon(pixmap);
}
