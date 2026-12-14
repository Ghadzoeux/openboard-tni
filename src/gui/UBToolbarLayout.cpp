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

#include "UBToolbarLayout.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QToolBar>
#include <QVBoxLayout>

#include "core/UBSettings.h"

#include "core/memcheck.h"

namespace
{
    const char* kOrderKey  = "Board/ToolbarOrder";
    const char* kHiddenKey = "Board/ToolbarHidden";
}

QPointer<QToolBar> UBToolbarLayout::sToolbar;
std::function<void()> UBToolbarLayout::sAfterRebuild;

void UBToolbarLayout::setAfterRebuild(std::function<void()> callback)
{
    sAfterRebuild = callback;
}
QList<QAction*> UBToolbarLayout::sDefaultActions;
QHash<QString, QAction*> UBToolbarLayout::sActionsById;

void UBToolbarLayout::init(QToolBar* toolbar)
{
    sToolbar = toolbar;
    sDefaultActions = toolbar->actions();
    sActionsById.clear();

    int separatorCount = 0;
    int otherCount = 0;
    foreach (QAction* action, sDefaultActions)
    {
        // identifiant stable : nom d'objet, ou nom généré dans l'ordre d'origine
        if (action->objectName().isEmpty())
        {
            if (action->isSeparator())
                action->setObjectName(QString("tniSeparator%1").arg(++separatorCount));
            else
                action->setObjectName(QString("tniItem%1").arg(++otherCount));
        }
        else if (action->isSeparator())
        {
            separatorCount++;
        }

        sActionsById.insert(action->objectName(), action);
    }

    rebuild();
}

QStringList UBToolbarLayout::defaultOrder()
{
    QStringList order;
    foreach (QAction* action, sDefaultActions)
        order << action->objectName();
    return order;
}

QStringList UBToolbarLayout::currentOrder()
{
    QStringList saved = UBSettings::settings()->value(kOrderKey, QStringList()).toStringList();
    QStringList defaults = defaultOrder();

    QStringList order;
    foreach (QString id, saved)
    {
        if (sActionsById.contains(id) && !order.contains(id))
            order << id;
    }

    // éléments absents de l'ordre enregistré (ajoutés par une version plus récente) :
    // placés après leur prédécesseur d'origine
    for (int i = 0; i < defaults.size(); i++)
    {
        QString id = defaults.at(i);
        if (order.contains(id))
            continue;

        int insertAt = 0;
        for (int j = i - 1; j >= 0; j--)
        {
            int pos = order.indexOf(defaults.at(j));
            if (pos >= 0)
            {
                insertAt = pos + 1;
                break;
            }
        }
        order.insert(insertAt, id);
    }

    return order;
}

QStringList UBToolbarLayout::hiddenItems()
{
    return UBSettings::settings()->value(kHiddenKey, QStringList()).toStringList();
}

QString UBToolbarLayout::label(const QString& id)
{
    QAction* action = sActionsById.value(id);
    if (!action)
        return id;

    if (action->isSeparator())
        return QObject::tr("— separator —");

    if (id == "tniColorBarAction")
        return QObject::tr("Colors");
    if (id == "tniShapeAction")
        return QObject::tr("Shape");
    if (id == "tniLineWidthAction")
        return QObject::tr("Line width");
    if (id == "tniEraserWidthAction")
        return QObject::tr("Eraser width");
    if (id == "tniSpacerAction")
        return QObject::tr("(space: pushes the following items to the right)");

    QString text = action->iconText();
    if (text.isEmpty())
        text = action->text();
    return text.remove('&');
}

void UBToolbarLayout::apply(const QStringList& order, const QStringList& hidden)
{
    UBSettings::settings()->setValue(kOrderKey, order);
    UBSettings::settings()->setValue(kHiddenKey, hidden);
    rebuild();
}

void UBToolbarLayout::resetToDefault()
{
    apply(defaultOrder(), QStringList());
}

void UBToolbarLayout::rebuild()
{
    if (!sToolbar)
        return;

    QStringList order = currentOrder();
    QStringList hidden = hiddenItems();

    // les actions de la barre ne sont pas créées par insertWidget (voir UBBoardController) :
    // elles peuvent être retirées puis remises sans être détruites
    foreach (QAction* action, sToolbar->actions())
        sToolbar->removeAction(action);

    foreach (QString id, order)
    {
        QAction* action = sActionsById.value(id);
        if (action && !hidden.contains(id))
            sToolbar->addAction(action);
    }

    if (sAfterRebuild)
        sAfterRebuild();
}

// ---------------------------------------------------------------------------------------------
// Onglet des Préférences
// ---------------------------------------------------------------------------------------------

UBToolbarPreferencesTab::UBToolbarPreferencesTab(QWidget* parent)
    : QWidget(parent)
    , mList(nullptr)
    , mLoading(false)
{
    setObjectName("toolbarTab");

    QVBoxLayout* layout = new QVBoxLayout(this);

    QLabel* help = new QLabel(tr("Order of the board toolbar items, from left to right. "
                                 "Uncheck an item to hide it. Changes apply immediately."), this);
    help->setWordWrap(true);
    layout->addWidget(help);

    QHBoxLayout* row = new QHBoxLayout();

    mList = new QListWidget(this);
    mList->setSelectionMode(QAbstractItemView::SingleSelection);
    // lignes hautes et cases larges : utilisable au stylet
    mList->setStyleSheet("QListWidget::item { min-height: 36px; }");
    QFont listFont = mList->font();
    listFont.setPointSize(listFont.pointSize() + 2);
    mList->setFont(listFont);
    connect(mList, SIGNAL(itemChanged(QListWidgetItem*)), this, SLOT(saveFromList()));
    row->addWidget(mList, 1);

    QVBoxLayout* buttons = new QVBoxLayout();
    QPushButton* up = new QPushButton(QString::fromUtf8("\xe2\x96\xb2"), this);     // ▲
    QPushButton* down = new QPushButton(QString::fromUtf8("\xe2\x96\xbc"), this);   // ▼
    up->setToolTip(tr("Move up (to the left)"));
    down->setToolTip(tr("Move down (to the right)"));
    foreach (QPushButton* b, QList<QPushButton*>() << up << down)
    {
        b->setMinimumSize(64, 56);
        QFont f = b->font();
        f.setPointSize(f.pointSize() + 8);
        b->setFont(f);
        b->setAutoRepeat(true);
    }
    connect(up, SIGNAL(clicked()), this, SLOT(moveUp()));
    connect(down, SIGNAL(clicked()), this, SLOT(moveDown()));
    buttons->addWidget(up);
    buttons->addWidget(down);
    buttons->addStretch(1);

    QPushButton* reset = new QPushButton(tr("Original order"), this);
    reset->setMinimumHeight(44);
    connect(reset, SIGNAL(clicked()), this, SLOT(resetOrder()));
    buttons->addWidget(reset);

    row->addLayout(buttons);
    layout->addLayout(row, 1);
}

void UBToolbarPreferencesTab::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    reload();
}

void UBToolbarPreferencesTab::reload()
{
    mLoading = true;
    int current = mList->currentRow();
    mList->clear();

    QStringList hidden = UBToolbarLayout::hiddenItems();
    foreach (QString id, UBToolbarLayout::currentOrder())
    {
        QListWidgetItem* item = new QListWidgetItem(UBToolbarLayout::label(id), mList);
        item->setData(Qt::UserRole, id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(hidden.contains(id) ? Qt::Unchecked : Qt::Checked);
    }

    if (current >= 0 && current < mList->count())
        mList->setCurrentRow(current);
    mLoading = false;
}

void UBToolbarPreferencesTab::moveUp()
{
    moveCurrent(-1);
}

void UBToolbarPreferencesTab::moveDown()
{
    moveCurrent(1);
}

void UBToolbarPreferencesTab::moveCurrent(int delta)
{
    int row = mList->currentRow();
    int target = row + delta;
    if (row < 0 || target < 0 || target >= mList->count())
        return;

    mLoading = true;
    QListWidgetItem* item = mList->takeItem(row);
    mList->insertItem(target, item);
    mList->setCurrentRow(target);
    mLoading = false;

    saveFromList();
}

void UBToolbarPreferencesTab::resetOrder()
{
    UBToolbarLayout::resetToDefault();
    reload();
}

void UBToolbarPreferencesTab::saveFromList()
{
    if (mLoading)
        return;

    QStringList order;
    QStringList hidden;
    for (int i = 0; i < mList->count(); i++)
    {
        QListWidgetItem* item = mList->item(i);
        QString id = item->data(Qt::UserRole).toString();
        order << id;
        if (item->checkState() == Qt::Unchecked)
            hidden << id;
    }

    UBToolbarLayout::apply(order, hidden);
}
